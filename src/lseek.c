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
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/queue.h>

#include "sysio.h"
#include "inode.h"
#include "file.h"

#include "sysio-symbols.h"

static _SYSIO_OFF_T
_sysio_lseek(int fd, _SYSIO_OFF_T offset, int whence)
{
	int	err;
	struct file *fil;
	_SYSIO_OFF_T off = 0;
	struct intnl_stat stbuf;

	err = 0;
	fil = _sysio_fd_find(fd);
	if (!fil) {
		err = -EBADF;
		goto out;
	}

	off = fil->f_pos;
	switch (whence) {
	
	case SEEK_SET:
		off = offset;
		break;
	case SEEK_CUR:
		off += offset;
		break;
	case SEEK_END:
		err =
		    (*fil->f_ino->i_ops.inop_getattr)(NULL,
						      fil->f_ino,
						      &stbuf);
		if (err)
			break;
		off = stbuf.st_size;
		off += offset;
		break;
	default:
		err = -EINVAL;
		goto out;
	}

	if (off < 0)
		err = -EINVAL;

out:
	if (err) {
		errno = -err;
		return -1;
	}
	return fil->f_pos = off;
}

#if _LARGEFILE64_SOURCE
#undef lseek64
sysio_sym_weak_alias(_sysio_lseek, lseek64)
#ifdef __GLIBC__
#undef __lseek64
sysio_sym_weak_alias(_sysio_lseek, __lseek64)
#endif
#ifdef REDSTORM
#undef __libc_lseek64
sysio_sym_weak_alias(_sysio_lseek, __libc_lseek64)
#endif
#endif

#undef lseek

extern off_t
lseek(int fd, off_t offset, int whence)
{
	_SYSIO_OFF_T off;
	off_t	rtn;
	SYSIO_ENTER;

	off = _sysio_lseek(fd, offset, whence);
	if (off < 0) {
		SYSIO_LEAVE;
		return -1;
	}
	rtn = (off_t )off;
	if ((_SYSIO_OFF_T )rtn != off) {
		errno = EINVAL;
		SYSIO_LEAVE;
		return -1;
	}
	SYSIO_LEAVE;
	return rtn;
}

#ifdef __GLIBC__
#undef __lseek
sysio_sym_weak_alias(lseek, __lseek)
#endif

#if 0
#ifdef __linux__
#undef llseek
int
llseek(unsigned int fd __IS_UNUSED,
       unsigned long offset_high __IS_UNUSED,
       unsigned long offset_low __IS_UNUSED,
       loff_t *result __IS_UNUSED,
       unsigned int whence __IS_UNUSED)
{

	/*
	 * Something is very wrong if this was called.
	 */
	errno = ENOTSUP;
	return -1;
}

#undef __llseek
sysio_sym_weak_alias(llseek, __llseek)
#endif
#endif
