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

#include <errno.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/queue.h>

#include "sysio.h"
#include "inode.h"
#include "file.h"

int
stat(const char *path, struct stat *buf)
{
	struct intent intent;
	int	err;
	struct pnode *pno;

	INTENT_INIT(&intent, INT_GETATTR, NULL, NULL);
	err = _sysio_namei(_sysio_root, path, 0, NULL, &pno);
	if (err)
		goto out;
	err =
	    pno->p_base->pb_ino->i_ops.inop_getattr(pno,
						    pno->p_base->pb_ino,
						    buf);
	P_RELE(pno);
out:
	if (err) {
		errno = -err;
		err = -1;
	}
	return err;
}

int
lstat(const char *path, struct stat *buf)
{
	struct intent intent;
	int	err;
	struct pnode *pno;

	INTENT_INIT(&intent, INT_GETATTR, NULL, NULL);
	err = _sysio_namei(_sysio_root, path, ND_NOFOLLOW, NULL, &pno);
	if (err)
		goto out;
	err =
	    pno->p_base->pb_ino->i_ops.inop_getattr(pno,
						    pno->p_base->pb_ino,
						    buf);
	P_RELE(pno);
out:
	if (err) {
		errno = -err;
		err = -1;
	}
	return err;
}

int
fstat(int fd, struct stat *buf)
{
	struct file *fil;
	int	err;

	err = 0;
	fil = _sysio_fd_find(fd);
	if (!fil) {
		err = -EBADF;
		goto out;
	}
	err = fil->f_ino->i_ops.inop_getattr(NULL, fil->f_ino, buf);
out:
	if (err) {
		errno = -err;
		err = -1;
	}
	return err;
}
