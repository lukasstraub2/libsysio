/*
 *    This Cplant(TM) source code is the property of Sandia National
 *    Laboratories.
 *
 *    This Cplant(TM) source code is copyrighted by Sandia National
 *    Laboratories.
 *
 *    The redistribution of this Cplant(TM) source code is subject to the
 *    terms of the GNU Lesser General Public License
 *    (see cit/LGPL or http://www.gnu.org/licenses/lgpl.html)
 *
 *    Cplant(TM) Copyright 1998-2006 Sandia Corporation. 
 *    Under the terms of Contract DE-AC04-94AL85000, there is a non-exclusive
 *    license for use of this work by or on behalf of the US Government.
 *    Export of this program may require a license from the United States
 *    Government.
 */

/*
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 * 
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 * 
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 *
 * Questions or comments about this library should be sent to:
 *
 * Lee Ward
 * Sandia National Laboratories, New Mexico
 * P.O. Box 5800
 * Albuquerque, NM 87185-1110
 *
 * lee@sandia.gov
 */

#include <stdio.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/queue.h>

#include "sysio.h"
#include "fs.h"
#include "mount.h"
#include "inode.h"
#include "dev.h"

/*
 * Support for path and index nodes.
 */

/*
 * Size of all names bucket-hash table.
 */
#ifndef NAMES_TABLE_LEN
#define NAMES_TABLE_LEN		251
#endif

/*
 * Active i-nodes in the system and the number of same.
 */
struct inodes_head _sysio_inodes;
static size_t n_inodes = 0;

/*
 * System table for rapid access to component names.
 */
static struct tree_node *names[NAMES_TABLE_LEN];

/*
 * Return slot index in names table given pointer to path base key.
 */
#define ncache_key_index(pbk) \
	((pbk)->pbk_name.hashval % NAMES_TABLE_LEN)

/*
 * Return ptr to slot in names table given hash value.
 */
#define ncache_slot(h) \
	(names[(h)] % NAMES_TABLE_LEN)

/*
 * Number of names tracked by the system.
 */
static size_t n_names = 0;
/*
 * Desired number of base path nodes to maintain.
 */
static size_t desired_names = (3 * NAMES_TABLE_LEN);
static size_t max_names;

/*
 * List of all path-nodes (aliases) that are not currently referenced.
 */
struct pnodes_head _sysio_idle_pnodes;

/*
 * The system root -- Aka `/'.
 */
struct pnode *_sysio_root = NULL;

#ifdef INO_CACHE_STATS
static struct {
	unsigned long long cst_iprobes;
	unsigned long long cst_ihits;
	unsigned long long cst_pbprobes;
	unsigned long long cst_pbhits;
	unsigned long long cst_preclaims;
	unsigned long long cst_pexamined;
	unsigned long long cst_pdismissed;
} cstats;

static void
ino_cstats_init()
{

	cstats.cst_iprobes = cstats.cst_ihits = 0;
	cstats.cst_pbprobes = cstats.cst_pbhits = 0;
	cstats.cst_preclaims =
	    cstats.cst_pexamined =
	    cstats.cst_pdismissed = 0;
}

#define INO_CST_UPDCNT(__which) \
	do { \
		(cstats.cst_##__which)++; \
	} while (0)
#else
#define INO_CST_UPDCNT(__which) \
	while (0)
#endif

/*
 * Initialize path and i-node support. Must be called before any other
 * routine in this module.
 */
int
_sysio_i_init()
{
	unsigned i;

	TAILQ_INIT(&_sysio_inodes);

	for (i = 0; i < NAMES_TABLE_LEN; i++)
		names[i] = NULL;

	TAILQ_INIT(&_sysio_idle_pnodes);

	max_names = desired_names;

#ifdef INO_CACHE_STATS
	ino_cstats_init();
#endif

	return 0;
}

/*
 * Garbage-collect idle i-nodes.
 */
static void
i_reclaim()
{
	struct inode *next, *ino;
	size_t	t;

	t = n_inodes / 2;
	next = _sysio_inodes.tqh_first;
	while (next) {
		ino = next;
		next = ino->i_nodes.tqe_next;
		if (ino->i_ref || ino->i_immune)
			continue;
		_sysio_i_gone(ino);
		if (n_inodes < t)
			break;
	}
}

static unsigned
hash(struct file_identifier *fid)
{
	size_t	n;
	unsigned char *ucp;
	unsigned hkey;

	n = fid->fid_len;
	ucp = fid->fid_data;
	hkey = 0;
	do {
		hkey <<= 1;
		hkey += *ucp++;
	} while (--n);
	return hkey;
}

/*
 * Allocate and initialize a new i-node. Returned i-node is referenced.
 *
 * NB: The passed file identifier is not copied. It is, therefor, up to the
 * caller to assure that the value is static until the inode is destroyed.
 */
struct inode *
_sysio_i_new(struct filesys *fs,
	     struct file_identifier *fid,
	     struct intnl_stat *stat,
	     unsigned immunity,
	     struct inode_ops *ops,
	     void *private)
{
	struct inode *ino;
	struct itable_entry *head;
	struct inode_ops operations;

	if (n_inodes > n_names) {
		/*
		 * This has become pretty badly skewed relative to
		 * the number of active nodes in the system. Try to
		 * correct that, now.
		 */
		i_reclaim();
	}

	ino = malloc(sizeof(struct inode));
	if (!ino)
		return NULL;
	ino->i_ops = *ops;
	operations = *ops;
	if (S_ISBLK(stat->st_mode) ||
	    S_ISCHR(stat->st_mode) ||
	    S_ISFIFO(stat->st_mode)) {
		struct inode_ops *o;

		/*
		 * Replace some operations sent with
		 * those from the device table.
		 */
		o = _sysio_dev_lookup(stat->st_mode, stat->st_rdev);
		operations.inop_open = o->inop_open;
		operations.inop_close = o->inop_close;
		operations.inop_read = o->inop_read;
		operations.inop_write = o->inop_write;
		operations.inop_pos = o->inop_pos;
		operations.inop_iodone = o->inop_iodone;
		operations.inop_fcntl = o->inop_fcntl;
		operations.inop_datasync = o->inop_datasync;
		operations.inop_ioctl = o->inop_ioctl;
	}
	I_INIT(ino, fs, stat, &operations, fid, immunity, private);
	ino->i_ref = 1;
	TAILQ_INSERT_TAIL(&_sysio_inodes, ino, i_nodes);
	head = &fs->fs_itbl[hash(fid) % FS_ITBLSIZ];
	LIST_INSERT_HEAD(head, ino, i_link);

	n_inodes++;
	assert(n_inodes);

	return ino;
}

/*
 * Find existing i-node given i-number and pointers to FS record
 * and identifier.
 */
struct inode *
_sysio_i_find(struct filesys *fs, struct file_identifier *fid)
{
	struct inode *ino;
	struct itable_entry *head;

	head = &fs->fs_itbl[hash(fid) % FS_ITBLSIZ];
	/*
	 * Look for existing.
	 */
	for (ino = head->lh_first; ino; ino = ino->i_link.le_next)
		if (ino->i_fid->fid_len == fid->fid_len &&
		    memcmp(ino->i_fid->fid_data,
			   fid->fid_data,
			   fid->fid_len) == 0) {
			I_REF(ino);
			INO_CST_UPDCNT(ihits);
			break;
		}

	INO_CST_UPDCNT(iprobes);
	return ino;
}

/*
 * Force reclaim of idle i-node.
 */
void
_sysio_i_gone(struct inode *ino)
{

	if (ino->i_ref)
		abort();
	if (!ino->i_zombie) 
		LIST_REMOVE(ino, i_link);
	TAILQ_REMOVE(&_sysio_inodes, ino, i_nodes);
	(*ino->i_ops.inop_gone)(ino);
	free(ino);

	assert(n_inodes);
	n_inodes--;
}

/*
 * Stale inode, zombie it and move it out of the way 
 */
void
_sysio_i_undead(struct inode *ino)
{
	
	if (ino->i_zombie)
		return;
	LIST_REMOVE(ino, i_link);
	ino->i_zombie = 1;
}

/*
 * Destroy path node and, if path base node is no longer referenced that
 * node as well.
 */
static void
_sysio_p_kill(struct pnode *pno)
{
	struct pnode_base *pb;

	pb = pno->p_base;
	_sysio_p_gone(pno);
	if (!(pb->pb_aliases.lh_first || pb->pb_children.lh_first))
		_sysio_pb_gone(pb);
}

/*
 * Garbage collect idle path (and base path) nodes tracked by the system.
 */
static void
p_reclaim(unsigned count)
{
	int	adjust;
	struct pnode *next, *pno;
	size_t	t;
	struct pnode_base *nxtpb, *pb;

	adjust = 0;
	if (count)
		adjust = 1;

	INO_CST_UPDCNT(preclaims);
	next = _sysio_idle_pnodes.tqh_first;
	if (!next)
		return;
	t = n_names / 2;
	do {
		INO_CST_UPDCNT(pexamined);
		pno = next;
		next = pno->p_idle.tqe_next;
		if (pno->p_ref)
			abort();
		if (pno->p_mount->mnt_root == pno) {
			/*
			 * We never reclaim mount points, here.
			 */
			continue;
		}
		nxtpb = pno->p_base;
		INO_CST_UPDCNT(pdismissed);
		_sysio_p_gone(pno);
		/*
		 * Have to run up the tree, too. We might
		 * have removed the last child from the parent
		 * as well.
		 */
		while ((pb = nxtpb)) {
			nxtpb = NULL;
			if (!(pb->pb_aliases.lh_first ||
				 pb->pb_children.lh_first)) {
				nxtpb = pb->pb_key.pbk_parent;
				_sysio_pb_gone(pb);
			}
		}
	} while ((!count || --count) && n_names > t && next);

	if (!adjust)
		return;

	if (n_names > t)
		max_names += t;
	else {
		max_names = t;
		if (max_names < desired_names)
			max_names = desired_names;
	}
}

static int
compar_pb_key(const struct pnode_base_key *pbk1,
	      const struct pnode_base_key *pbk2)
{

	if (pbk1->pbk_parent < pbk2->pbk_parent)
		return -1;
	if (pbk1->pbk_parent > pbk2->pbk_parent)
		return 1;

	if (pbk1->pbk_name.len < pbk2->pbk_name.len)
		return -1;
	if (pbk1->pbk_name.len > pbk2->pbk_name.len)
		return 1;

	if (pbk1->pbk_name.hashval < pbk2->pbk_name.hashval)
		return -1;
	if (pbk1->pbk_name.hashval > pbk2->pbk_name.hashval)
		return 1;

	return strncmp(pbk1->pbk_name.name,
		       pbk2->pbk_name.name,
		       pbk1->pbk_name.len);
}

/*
 * Insert a path base node into the system name cache.
 */
static void
ncache_insert(struct pnode_base *pb)
{

	if (_sysio_tree_search(&pb->pb_tentry,
			       &names[ncache_key_index(&pb->pb_key)],
			       (int (*)(const void *,
			       		const void *))compar_pb_key) !=
	    &pb->pb_tentry)
		abort();
}

/*
 * Delete path base node from the system name cache.
 */
static void
ncache_delete(struct pnode_base *pb)
{

	if (_sysio_tree_delete(&pb->pb_key,
			       &names[ncache_key_index(&pb->pb_key)],
			       (int (*)(const void *,
			       		const void *))compar_pb_key) !=
	    &pb->pb_tentry)
		abort();
}

/*
 * Lookup path base node in the system name cache given key info.
 */
static struct pnode_base *
ncache_lookup(struct pnode_base_key *pbk)
{
	struct tree_node *tn;

	tn =
	    _sysio_tree_find(pbk,
	   		     &names[ncache_key_index(pbk)],
			     (int (*)(const void *,
			     	      const void *))compar_pb_key);
	return tn ? TREE_ENTRY(tn, pnode_base, pb_tentry) : NULL;
}

/*
 * Allocate and initialize a new base path node.
 */
struct pnode_base *
_sysio_pb_new(struct qstr *name, struct pnode_base *parent, struct inode *ino)
{
	struct pnode_base *pb;

	if (n_names > max_names) {
		/*
		 * Try to limit growth.
		 */
		p_reclaim(0);
	}

	pb = malloc(sizeof(struct pnode_base) + name->len);
	if (!pb)
		return NULL;

	pb->pb_key.pbk_name = *name;
	pb->pb_key.pbk_parent = parent;
	if (pb->pb_key.pbk_name.len) {
		char	*cp;

		pb->pb_tentry.tn_key = &pb->pb_key;
		pb->pb_tentry.tn_left = pb->pb_tentry.tn_right = NULL;
		/*
		 * Copy the passed name.
		 *
		 * We have put the space for the name immediately behind
		 * the record in order to maximize spatial locality.
		 */
		cp = (char *)pb + sizeof(struct pnode_base);
		(void )strncpy(cp, name->name, name->len);
		pb->pb_key.pbk_name.name = cp;
		pb->pb_key.pbk_name.hashval = name->hashval;
		ncache_insert(pb);
	}

	pb->pb_ino = ino;
	LIST_INIT(&pb->pb_children);
	LIST_INIT(&pb->pb_aliases);
	if (parent)
		LIST_INSERT_HEAD(&parent->pb_children, pb, pb_sibs);

	n_names++;
	assert(n_names);

	return pb;
}

/*
 * Destroy base path node, releasing resources back to the system.
 *
 * NB: Caller must release the inode referenced by the record.
 */
static void
pb_destroy(struct pnode_base *pb)
{

	assert(n_names);
	n_names--;

	assert(!pb->pb_aliases.lh_first);
	assert(!pb->pb_children.lh_first);
	assert(!pb->pb_ino);
	if (pb->pb_key.pbk_name.len)
		ncache_delete(pb);
	if (pb->pb_key.pbk_parent)
		LIST_REMOVE(pb, pb_sibs);

	free(pb);
}

/*
 * Force reclaim of idle base path node.
 */
void
_sysio_pb_gone(struct pnode_base *pb)
{

	if (pb->pb_ino) {
		I_RELE(pb->pb_ino);
		if (!pb->pb_ino->i_ref)
			_sysio_i_gone(pb->pb_ino);
	}
	pb->pb_ino = NULL;

	pb_destroy(pb);
}

/*
 * Clean up the namespace graph after an unlink.
 */
static void
_sysio_pb_disconnect(struct pnode_base *pb)
{
	struct pnode *pno;

	/*
	 * Disconnect all aliases associated with the referenced base node.
	 */
	pno = pb->pb_aliases.lh_first;
	do {
		assert(pno->p_parent != pno);
		pno->p_parent = NULL;
	} while ((pno = pno->p_links.le_next));
	/*
	 * Remove name from the names cache so that it can't
	 * be found anymore.
	 */
	if (pb->pb_key.pbk_name.len)
		ncache_delete(pb);
	else
		abort();
	pb->pb_key.pbk_name.len = 0;
}

#ifdef ZERO_SUM_MEMORY
/*
 * Shutdown
 */
void
_sysio_i_shutdown()
{

#ifdef INO_CACHE_STATS
	_sysio_cprintf("inode: probe %llu, hit %llu\n",
		       cstats.cst_iprobes,
		       cstats.cst_ihits);
	_sysio_cprintf("pbnode: probe %llu, hit %llu\n",
		       cstats.cst_pbprobes,
		       cstats.cst_pbhits);
	_sysio_cprintf("pnode: reclaims %llu, examined %llu dismissed %llu\n",
		       cstats.cst_preclaims,
		       cstats.cst_pexamined,
		       cstats.cst_pdismissed);
#endif
	max_names = desired_names;

	return;
}
#endif

/*
 * Return path tracked by the path ancestor chain.
 *
 * If the buf pointer is NULL, a buffer large enough to hold the path
 * is allocated from the heap.
 */

int
_sysio_p_path(struct pnode *pno, char **bufp, size_t size)
{
	struct pnode *cur;
	size_t	len;
	size_t	n;
	char	*cp;

	cur = pno;

	if (!size && bufp && *bufp)
		return -EINVAL;

	/*
	 * Walk up the tree to the root, summing the component name
	 * lengths and counting the vertices.
	 */
	len = 0;
	n = 0;
	do {
		/*
		 * If this is a covering path-node then the name should be
		 * the *covered* nodes name, not this one unless we are at
		 * the root of the name-space.
		 */
		while (pno == pno->p_mount->mnt_root &&
		       pno != pno->p_parent)
			pno = pno->p_mount->mnt_covers;

		/*
		 * Add length of this component to running sum and
		 * account for this vertex.
		 */
		assert((len >= pno->p_base->pb_key.pbk_name.len &&
			(size_t )~0 - pno->p_base->pb_key.pbk_name.len > len) ||
		       (size_t )~0 - len > pno->p_base->pb_key.pbk_name.len);
		len += pno->p_base->pb_key.pbk_name.len;
		n++;
		assert(n);
		pno = pno->p_parent;
	} while (pno && pno != pno->p_parent);
	if (!pno)
		return -ENOENT;

	if (!*bufp)
		size = len + n + 1;
	if (len >= size || n >= size - len)
		return -ERANGE;
	if (!*bufp) {
		/*
		 * Allocate path buffer from the heap.
		 */
		*bufp = malloc(size * sizeof(char));
		if (!*bufp)
			return -ENOMEM;
	}

	/*
	 * Fill in the path buffer.
	 */
	pno = cur;
	cp = *bufp + len + n;
	*cp = '\0';					/* NUL terminate */
	do {
		/*
		 * If this is a covering path-node then the name should be
		 * the *covered* nodes name, not this one unless we are at
		 * the root of the name-space.
		 */
		while (pno == pno->p_mount->mnt_root &&
		       pno != pno->p_parent )
			pno = pno->p_mount->mnt_covers;

		/*
		 * Add component and separator.
		 */
		cp -= pno->p_base->pb_key.pbk_name.len;
		(void )memcpy(cp, pno->p_base->pb_key.pbk_name.name,
			      pno->p_base->pb_key.pbk_name.len);

		*--cp = PATH_SEPARATOR;
		pno = pno->p_parent;
	} while (pno != pno->p_parent);

	return 0;
}

/*
 * Allocate, initialize and establish appropriate links for new path (alias)
 * node.
 */
struct pnode *
_sysio_p_new_alias(struct pnode *parent,
		   struct pnode_base *pb,
		   struct mount *mnt)
{
	struct pnode *pno;

	pno = malloc(sizeof(struct pnode));
	if (!pno)
		return NULL;

	pno->p_ref = 1;
	pno->p_parent = parent;
	if (!pno->p_parent)
		pno->p_parent = pno;
	pno->p_base = pb;
	pno->p_mount = mnt;
	pno->p_cover = NULL;
	LIST_INSERT_HEAD(&pb->pb_aliases, pno, p_links);

	return pno;
}

#ifdef P_DEBUG
/*
 * Thread-safe strerror.
 *
 * Returns string describing the passed error number or NULL on failure.
 */
static char *
x_strerror(int err)
{
	char	*s;
	size_t	buflen;
	void	*p;
	int	myerr;

	s = NULL;
	buflen = 16;
	for (;;) {
		buflen <<= 1;
		p = realloc(s, buflen);
		if (!p)
			free(s);
		s = p;
		if (!s)
			break;
		myerr = 0;
#if defined(_XOPEN_SOURCE) && _XOPEN_SOURCE >= 600
		if (strerror_r(err, s, buflen) != 0)
			myerr = errno;
#elif defined(__GNU__)
		 {
			p = strerror_r(err, s, buflen);
			if (!p)
				myerr = EINVAL;
			else if (p != s) {
				(void )strncpy(s, (char *)p, buflen - 1);
				s[buflen = 1] = '\0';
			}
			if (!myerr && strlen(s) == buflen - 1)
				myerr = ERANGE;
		}
#else
#error I do not know whtat strerror_r returns
#endif
		if (!myerr)
			break;
		if (myerr == ERANGE)
			continue;
		free(s);
		s = NULL;
		errno = myerr;
		break;
	}
	return s;
}

void
_sysio_p_show(const char *pre, struct pnode *pno)
{
	int	err;
	char	*path;
	static char error_message[] = "<ERROR>";

	path = NULL;
	if ((err = _sysio_p_path(pno, &path, 0)) != 0) {
		char	*s;

		s = x_strerror(-err);
		if (!s ||(path = malloc(strlen(s) + 2 + 1)) == NULL) {
			if (s)
				free(s);
			path = error_message;
		} else {
			(void )sprintf(path, "<%s>", s);
			free(s);
		}
	}
	_sysio_diag_printf(pre, "%x:%x %s\n", pno->p_mount, pno, path);
	if (path != error_message)
		free(path);
}
#endif

/*
 * For reclamation of idle path (alias) node.
 */
void
_sysio_p_gone(struct pnode *pno)
{
	assert(!pno->p_ref);
	assert(!pno->p_cover);

#ifdef P_DEBUG
	_sysio_p_show("P_GONE", pno);
#endif
	TAILQ_REMOVE(&_sysio_idle_pnodes, pno, p_idle);
	LIST_REMOVE(pno, p_links);

	free(pno);
}

/*
 * (Re)Validate passed path node.
 */
int
_sysio_p_validate(struct pnode *pno, struct intent *intnt, const char *path)
{
	struct inode *ino;
	int	err;

	if (!(pno && pno->p_parent))
		return -ENOENT;

	ino = pno->p_base->pb_ino;
	err = PNOP_LOOKUP(pno, &ino, intnt, path);
	if (!err) {
		if (pno->p_base->pb_ino == NULL) {
			/*
			 * Make valid.
			 */
			pno->p_base->pb_ino = ino;
		} else if (pno->p_base->pb_ino != ino) {
			/*
			 * Path resolves to a different inode, now. The
			 * currently attached inode, then, is stale.
			 */
			err = -ESTALE;
			I_RELE(ino);
		}
	} else if (pno->p_base->pb_ino)
		_sysio_pb_disconnect(pno->p_base);
	return err;
}

/*
 * Find (or create!) an alias for the given parent and name. A misnomer,
 * really -- This is a "lookup". Returned path node is referenced.
 */
int
_sysio_p_find_alias(struct pnode *parent,
		    struct qstr *name,
		    struct pnode **pnop)
{
	struct pnode_base *pb;
	struct pnode_base_key key;
	int	err;
	struct pnode *pno;

	if (!parent)
		return -ENOENT;

	/*
	 * Find the named child.
	 */
	pb = NULL;
	if (name->len) {
		/*
		 * Try the names table.
		 */
		INO_CST_UPDCNT(pbprobes);
		key.pbk_name = *name;
		key.pbk_parent = parent->p_base;
		pb = ncache_lookup(&key);
		if (pb)
			INO_CST_UPDCNT(pbhits);
	}
	if (!pb) {
		/*
		 * None found, create new child.
		 */
		pb = _sysio_pb_new(name, parent->p_base, NULL);
		if (!pb)
			return -ENOMEM;
	}
	/*
	 * Now find the proper alias. It's the one with the passed
	 * parent.
	 */
	err = 0;
	pno = pb->pb_aliases.lh_first;
	while (pno) {
		if (pno->p_parent == parent) {
			P_REF(pno);
			break;
		}
		pno = pno->p_links.le_next;
	}
	if (!pno) {
		/*
		 * Hmm. No alias. Create one.
		 */
		pno = _sysio_p_new_alias(parent, pb, parent->p_mount);
		if (!pno)
			err = -ENOMEM;
	}
	if (!err) {
#ifdef P_DEBUG
		_sysio_p_show("P_FIND_ALIAS", pno);
#endif
		*pnop = pno;
	}
	return err;
}

#if 0
/*
 * Prune idle path base nodes from the passed sub-tree, including the root.
 */
static void
_sysio_prune(struct pnode_base *rpb)
{
	struct pnode_base *nxtpb, *pb;

	nxtpb = rpb->pb_children.lh_first;
	while ((pb = nxtpb)) {
		nxtpb = pb->pb_sibs.le_next;
		if (pb->pb_aliases.lh_first)
			continue;
		if (pb->pb_children.lh_first) {
			_sysio_prune(pb);
			continue;
		}
		_sysio_pb_gone(pb);
	}
	if (rpb->pb_children.lh_first)
		return;
	_sysio_pb_gone(rpb);
}
#endif

/*
 * Prune idle nodes from the passed sub-tree, including the root.
 *
 * Returns the number of aliases on the same mount that could not be pruned.
 * i.e. a zero return means the entire sub-tree is gone.
 */
size_t
_sysio_p_prune(struct pnode *root)
{
	size_t	count;
	struct pnode_base *nxtpb, *pb;
	struct pnode *nxtpno, *pno;

	count = 0;
	nxtpb = root->p_base->pb_children.lh_first;
	while ((pb = nxtpb)) {
		nxtpb = pb->pb_sibs.le_next;
		nxtpno = pb->pb_aliases.lh_first;
#if 0
		if (!nxtpno) {
			_sysio_prune(pb);
			continue;
		}
#endif
		while ((pno = nxtpno)) {
			nxtpno = pno->p_links.le_next;
			if (pno->p_mount != root->p_mount) {
				/*
				 * Not the alias we were looking for.
				 */
				continue;
			}
			if (pno->p_base->pb_children.lh_first) {
				/*
				 * Node is interior. Recurse.
				 */
				count += _sysio_p_prune(pno);
				continue;
			}
			if (pno->p_ref) {
				/*
				 * Can't prune; It's active.
				 */
				count++;
				continue;
			}
			assert(!pno->p_cover);		/* covered => ref'd! */
			/*
			 * Ok to prune.
			 */
			if (pno->p_mount->mnt_root == pno) {
#ifndef AUTOMOUNT_FILE_NAME
				count++;
				continue;
#else
				/*
				 * This is an automount-point. Must
				 * unmount before reclaim.
				 */
				P_REF(pno);
				if (_sysio_do_unmount(pno->p_mount) != 0) {
					P_RELE(pno);
					count++;
				}
				continue;
#endif
			}
			_sysio_p_kill(pno);
		}
	}

	if (count) {
		/*
		 * Can't get the root or we disconnect the sub-trees.
		 */
		if (root->p_ref)
			count++;
		return count;
	}

	/*
	 * All that is left is the root. Try for it too.
	 */
	if (root->p_ref) {
		count++;
	} else if (root->p_mount->mnt_root == root) {
#ifndef AUTOMOUNT_FILE_NAME
		count++;
#else
		/*
		 * This is an automount-point. Must
		 * unmount before reclaim.
		 */
		P_REF(root);
		if (_sysio_do_unmount(root->p_mount) != 0) {
			P_RELE(root);
			count++;
		}
#endif
	} else
		_sysio_p_kill(root);

	return count;
}

/*
 * Return path tracked by the base path node ancestor chain.
 *
 * Remember, base path nodes track the path relative to the file system and
 * path (alias) nodes track path relative to our name space -- They cross
 * mount points.
 */
int
_sysio_pb_pathof(struct pnode_base *pb, const char separator, char **pathp)
{
	size_t	len, n;
	struct pnode_base *tmp;
	char	*buf;
	char	*cp;

	/*
	 * First pass: Traverse to the root of the sub-tree, remembering
	 * lengths.
	 */
	len = 0;
	tmp = pb;
	do {
		n = tmp->pb_key.pbk_name.len;
		len += tmp->pb_key.pbk_name.len;
		if (n)
			len++;
		tmp = tmp->pb_key.pbk_parent;
	} while (tmp);
	if (tmp && !tmp->pb_key.pbk_name.len)
		return -ENOENT;
	if (!len)
		len++;
	/*
	 * Alloc space.
	 */
	buf = malloc(len + 1);
	if (!buf)
		return -ENOMEM;
	/*
	 * Fill in the path buffer -- Backwards, since we're starting
	 * from the end.
	 */
	cp = buf;
	*cp = separator;
	cp += len;
	*cp = '\0';					/* NUL term */
	tmp = pb;
	do {
		cp -= tmp->pb_key.pbk_name.len;
		n = tmp->pb_key.pbk_name.len;
		if (n) {
			(void )strncpy(cp, tmp->pb_key.pbk_name.name, n);
			*--cp = separator;
		}
		tmp = tmp->pb_key.pbk_parent;
	} while (tmp);

	*pathp = buf;
	return 0;
}

/*
 * Return path tracked by the base path node ancestor chain.
 *
 * NB: Deprecated.
 */
char *
_sysio_pb_path(struct pnode_base *pb, const char separator)
{
	int	err;
	char	*path;

	err = _sysio_pb_pathof(pb, separator, &path);
	if (err) {
		if (err == -ENOMEM)
			return NULL;
		path = malloc(1);
		if (path == NULL)
			return NULL;
		*path = '\0';
	}
	return path;
}

/*
 * Common set attributes routine.
 */
int
_sysio_p_setattr(struct pnode *pno,
		 unsigned mask,
		 struct intnl_stat *stbuf)
{

	if (IS_RDONLY(pno))
		return -EROFS;

	/*
	 * Determining permission to change the attributes is
	 * difficult, at best. Just try it.
	 */
	return PNOP_SETATTR(pno, mask, stbuf);
}

/*
 * Perform link operation; old to new.
 */
int
_sysio_p_link(struct pnode *old, struct pnode *new)
{
	int	err;

	if (S_ISDIR(old->p_base->pb_ino->i_stbuf.st_mode))
		return -EPERM;
	if (new->p_base->pb_ino)
		return -EEXIST;
	/*
	 * Make sure they aren't trying to link across a mount-point.
	 *
	 * NB: Arguably, should check that the root pnodes are the same.
	 * However, that would allow linking across bound mounts. I'm thinking
	 * we don't want to allow that. Though, I don't really know why not.
	 * I'm a pedant?
	 */
	if (old->p_mount != new->p_mount)
		return -EXDEV;
	if (IS_RDONLY(new->p_parent))
		return -EROFS;
	err = PNOP_LINK(old, new);
	if (err)
		return err;
	new->p_base->pb_ino = old->p_base->pb_ino;
	I_REF(new->p_base->pb_ino);
	return 0;
}

/*
 * Perform unlink operation on some pnode.
 */
int
_sysio_p_unlink(struct pnode *pno)
{
	int	err;

	if (IS_RDONLY(pno))
		return -EROFS;
	if (!pno->p_base->pb_ino)
		return -ENOENT;					/* huh? */
	if (S_ISDIR(pno->p_base->pb_ino->i_stbuf.st_mode))
		return -EISDIR;
	/*
	 * Call the FS implementation.
	 */
	err = PNOP_UNLINK(pno);
	if (err)
		return err;
	/*
	 * Clean the namespace graphs to reflect the unlink.
	 */
	_sysio_pb_disconnect(pno->p_base);
	return 0;
}

/*
 * Perform symlink operation; oldpath to new.
 */
int
_sysio_p_symlink(const char *oldpath, struct pnode *new)
{

	if (new->p_base->pb_ino)
		return -EEXIST;
	if (IS_RDONLY(new->p_parent))
		return -EROFS;
	return PNOP_SYMLINK(new, oldpath);
}

/*
 * Perform remove directory operation on some pnode.
 */
int
_sysio_p_rmdir(struct pnode *pno)
{
	int	err;

	if (IS_RDONLY(pno))
		return -EROFS;
	if (!pno->p_base->pb_ino)
		return -ENOENT;					/* huh? */
	if (!S_ISDIR(pno->p_base->pb_ino->i_stbuf.st_mode))
		return -ENOTDIR;
	/*
	 * Don't allow unlink of a root or a mount point.
	 */
	if (pno->p_cover || pno->p_mount->mnt_root == pno)
		return -EBUSY;
	/*
	 * Call the FS implementation.
	 */
	err = PNOP_RMDIR(pno);
	if (err)
		return err;
	/*
	 * Clean the namespace graphs to reflect the unlink.
	 */
	_sysio_pb_disconnect(pno->p_base);
	return 0;
}

/*
 * Perform rename operation on some pnode.
 */
int
_sysio_p_rename(struct pnode *old, struct pnode *new)
{
	struct pnode_base *nxtpb, *pb;
	int	err;

	/*
	 * Check for rename to self.
	 */
	if (old == new)
		return 0;

	/*
	 * No xdev renames please.
	 */
	if (old->p_mount->mnt_fs != new->p_mount->mnt_fs)
		return -EXDEV;

	/*
	 * Must not be a read-only mount.
	 *
	 * NB: Invariant old->p_mount->mnt_fs == new->p_mount->mnt_fs.
	 */
	if (IS_RDONLY(new))
		return -EROFS;

	/*
	 * Don't allow mount points to move.
	 */
	if (old->p_mount->mnt_root == old ||
	    old->p_cover ||
	    new->p_mount->mnt_root == new)
		return -EBUSY;

	/*
	 * Make sure the old pnode can't be found in the ancestor chain
	 * for the new. If it can, they are trying to move into a subdirectory
	 * of the old.
	 */
	nxtpb = new->p_base;
	do {
		pb = nxtpb;
		nxtpb = pb->pb_key.pbk_parent;
		if (pb == old->p_base)
			return -EINVAL;
	} while (nxtpb);

	if (new->p_base->pb_ino) {
		/*
		 * Existing entry. We're replacing the new. Make sure that's
		 * ok.
		 */
		if (S_ISDIR(new->p_base->pb_ino->i_stbuf.st_mode)) {
			if (!S_ISDIR(old->p_base->pb_ino->i_stbuf.st_mode))
				return -EISDIR;
		} else if (S_ISDIR(old->p_base->pb_ino->i_stbuf.st_mode))
			return -ENOTDIR;
	}

	/*
	 * Give the op a try.
	 */
	err = PNOP_RENAME(old, new);
	if (err)
		return err;
	/*
	 * Disconnect the old.
	 */
	_sysio_pb_disconnect(old->p_base);
	/*
	 * Disconnect the new if positive. We want new lookups
	 * to find the just renamed entity.
	 */
	if (new->p_base->pb_ino)
		_sysio_pb_disconnect(new->p_base);
	return 0;
}

/*
 * Do nothing.
 */
void
_sysio_do_noop()
{

	return;
}

/*
 * Abort.
 */
void
_sysio_do_illop()
{

	abort();
}

/*
 * Return -EBADF
 */
int
_sysio_do_ebadf()
{

	return -EBADF;
}

/*
 * Return -EINVAL
 */
int
_sysio_do_einval()
{

	return -EINVAL;
}

/*
 * Return -ENOENT
 */
int
_sysio_do_enoent()
{

	return -ENOENT;
}

/*
 * Return -ESPIPE
 */
int
_sysio_do_espipe()
{

	return -ESPIPE;
}

/*
 * Return -EISDIR
 */
int
_sysio_do_eisdir()
{

	return -EISDIR;
}

/*
 * Return -ENOSYS
 */
int
_sysio_do_enosys()
{

	return -ENOSYS;
}


/*
 * Return -ENODEV
 */
int
_sysio_do_enodev()
{

	return -ENODEV;
}
