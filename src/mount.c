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
 *    Cplant(TM) Copyright 1998-2003 Sandia Corporation. 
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

#include <stdlib.h>
#include <errno.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/queue.h>

#include "sysio.h"
#include "fs.h"
#include "mount.h"
#include "inode.h"

/*
 * File system and volume mount support.
 */

/*
 * Active mounts.
 */
static LIST_HEAD(, mount) mounts;

/*
 * Initialization. Must be called before any other routine in this module.
 */
int
_sysio_mount_init()
{

	LIST_INIT(&mounts);
	return 0;
}

/*
 * Mount rooted sub-tree somewhere in the existing name space.
 */
int
_sysio_do_mount(struct filesys *fs,
		struct pnode_base *rootpb,
		unsigned flags,
		struct pnode *tocover,
		struct mount **mntp)
{
	struct mount *mnt;
	int	err;
	struct stat stbuf;
	struct inode *ino;

	/*
	 * It's really poor form to allow the new root to be
	 * descendant of the pnode being covered.the one being covered.
	 */
	if (tocover) {
		struct pnode_base *pb;

		for (pb = rootpb;
		     pb && pb != tocover->p_base;
		     pb = pb->pb_parent)
			;
		if (pb == tocover->p_base)
			return -EBUSY;
	}

	/*
	 * Alloc
	 */
	mnt = malloc(sizeof(struct mount));
	if (!mnt)
		return -ENOMEM;
	err = 0;
	/*
	 * Init enough to make the mount record usable to the path node
	 * generation routines.
	 */
	mnt->mnt_fs = fs;
	mnt->mnt_flags = flags;
	/*
	 * Get alias for the new root.
	 */
	mnt->mnt_root = _sysio_p_new_alias(NULL, rootpb, mnt);
	if (!mnt->mnt_root) {
		err = -ENOMEM;
		goto error;
	}
	ino = mnt->mnt_root->p_base->pb_ino;
	err = ino->i_ops.inop_getattr(mnt->mnt_root, ino, &stbuf);
	if (err)
		goto error;
	/*
	 * Begtter be a directory object!
	 */
	if (!S_ISDIR(stbuf.st_mode)) {
		err = -ENOTDIR;
		goto error;
	}
	/*
	 * Cover up the mount point.
	 */
	mnt->mnt_covers = tocover;
	if (!mnt->mnt_covers) {
		/*
		 * New graph; It covers itself.
		 */
		mnt->mnt_covers = tocover = mnt->mnt_root;
	}
	tocover->p_cover = mnt->mnt_root;

	LIST_INSERT_HEAD(&mounts, mnt, mnt_link);

	*mntp = mnt;
	return 0;

error:
	if (mnt->mnt_root) {
		P_RELE(mnt->mnt_root);
		_sysio_p_prune(mnt->mnt_root);
	}
	free(mnt);
	return err;
}

/*
 * Remove mounted sub-tree from the system.
 */
int
_sysio_do_unmount(struct mount *mnt)
{
	struct pnode *root;
	struct filesys *fs;

	root = mnt->mnt_root;
	if (root->p_cover && root->p_cover != root) {
		/*
		 * Active mount.
		 */
		return -EBUSY;
	}
	assert(mnt->mnt_covers->p_cover == root);
	if (_sysio_p_prune(root) != 1) {
		/*
		 * Active aliases.
		 */
		return -EBUSY;
	}
	/*
	 * Root too. We're committed now.
	 */
	P_RELE(root);
	root->p_cover = NULL;
	if (_sysio_p_prune(root))
		abort();
	/*
	 * Break linkage in name space.
	 */
	mnt->mnt_covers->p_cover = NULL;
	/*
	 * Remove from mount table.
	 */
	LIST_REMOVE(mnt, mnt_link);
	/*
	 * Release mount record resource.
	 */
	fs = mnt->mnt_fs;
	free(mnt);
	FS_RELE(fs);

	return 0;
}

/*
 * Establish the system name space.
 */
int
_sysio_mount_root(const char *source,
		  const char *fstype,
		  unsigned flags,
		  const void *data)
{
	struct fsswent *fssw;
	int	err;
	struct mount *mnt;

	if (_sysio_root)
		return -EBUSY;

	fssw = _sysio_fssw_lookup(fstype);
	if (!fssw)
		return -ENODEV;

	err = (*fssw->fssw_ops.fsswop_mount)(source, flags, data, NULL, &mnt);
	if (err)
		return err;

	_sysio_root = mnt->mnt_root;

	return 0;
}

int
mount(const char *source,
      const char *target,
      const char *filesystemtype,
      unsigned long mountflags,
      const void *data)
{
	int	err;
	struct fsswent *fssw;
	struct intent intent;
	struct pnode *tgt;
	struct mount *mnt;

	/*
	 * Find the file system switch entry specified.
	 */
	fssw = _sysio_fssw_lookup(filesystemtype);
	if (!fssw)
		return -ENODEV;

	/*
	 * Look up the target path node.
	 */
        INTENT_INIT(&intent, INT_GETATTR, NULL, NULL);
	err = _sysio_namei(_sysio_root, target, 0, &intent, &tgt);
	if (err)
		goto out;

	if (tgt == _sysio_root) {
		/*
		 * Attempting to mount over root.
		 */
		err = -EBUSY;
		goto error;
	}

	/*
	 * Do the deed.
	 */
	err =
	    (*fssw->fssw_ops.fsswop_mount)(source,
					   mountflags,
					   data,
					   tgt,
					   &mnt);
error:
	P_RELE(tgt);
out:
	if (err) {
		errno = -err;
		err = -1;
	}
	return err;
}

int
umount(const char *target)
{
	int	err;
	struct pnode *pno;

	/*
	 * Look up the target path node.
	 */
	err = _sysio_namei(_sysio_root, target, 0, NULL, &pno);
	if (err)
		goto out;

	/*
	 * Do the deed.
	 */
	if (!pno->p_cover) {
		err = -EINVAL;
		goto error;
	}
	assert(pno->p_mount);
	err = _sysio_do_unmount(pno->p_mount);

error:
	P_RELE(pno);
out:
	if (err) {
		errno = -err;
		err = -1;
	}
	return err;
}

/*
 * Unmount all file systems -- Usually as part of shutting everything down.
 */
int
_sysio_unmount_all()
{
	int	err;
	struct mount *mnt;
	struct pnode *pno;

	err = 0;
	while ((mnt = mounts.lh_first)) {
		pno = mnt->mnt_root;
		err = _sysio_do_unmount(mnt);
		if (err)
			break;
		if (pno == _sysio_root)
			_sysio_root = NULL;
	}

	return err;
}
