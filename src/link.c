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
 *    Cplant(TM) Copyright 1998-2007 Sandia Corporation. 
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

#include <string.h>
#include <errno.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/queue.h>

#include "sysio.h"
#include "mount.h"
#include "inode.h"
#include "sysio-symbols.h"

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
	PB_SET_ASSOC(new->p_base, old->p_base->pb_ino);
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
	_sysio_i_undead(pno->p_base->pb_ino);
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
	_sysio_i_undead(pno->p_base->pb_ino);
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
int
SYSIO_INTERFACE_NAME(link)(const char *oldpath, const char *newpath)
{
	struct intent intent;
	int	err;
	struct pnode *old, *new;
	SYSIO_INTERFACE_DISPLAY_BLOCK;

	SYSIO_INTERFACE_ENTER(link, "%s%s", oldpath, newpath);
	old = new = NULL;
	err = 0;
	do {
		INTENT_INIT(&intent, 0, NULL, NULL);
		err =
		    _sysio_namei(_sysio_cwd, oldpath, 0, &intent, &old);
		if (err)
			break;
		P_REF(old);
		P_PUT(old);
		INTENT_INIT(&intent, INT_UPDPARENT, NULL, NULL);
		err =
		    _sysio_namei(_sysio_cwd, newpath, ND_NEGOK, &intent, &new);
		if (err)
			break;
		P_REF(new);
		P_PUT(new);
		if (new->p_base->pb_ino) {
			err = -EEXIST;
			break;
		}
		_sysio_p_get2(old, new->p_parent);
		err = _sysio_p_link(old, new);
		P_PUT(new->p_parent);
		P_PUT(old);
	} while (0);
	if (new)
		P_RELE(new);
	if (old)
		P_RELE(old);
	SYSIO_INTERFACE_RETURN(err ? -1 : 0, err, link, "%d", 0);
}

#ifdef REDSTORM
#undef __link
sysio_sym_weak_alias(SYSIO_INTERFACE_NAME(link), 
		     PREPEND(__, SYSIO_INTERFACE_NAME(link)))
#endif
