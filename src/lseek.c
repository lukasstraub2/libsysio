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

static off64_t
_sysio_lseek(int fd, off64_t offset, int whence)
{
	int	err;
	struct file *fil;
	off_t	off = 0;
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

sysio_sym_weak_alias(_sysio_lseek, lseek64)

#undef lseek

extern off_t
lseek(int fd, off_t offset, int whence)
{

	return (off_t )_sysio_lseek(fd, offset, whence);
}

#if defined(__GLIBC__) && defined(ALPHA_LINUX)

off_t
__lseek(int fd, off_t offset, int whence)
{
	return lseek(fd, offset, whence);
}

loff_t 
__lseek64( int fd, loff_t offset, int whence) 
{
  return lseek( fd, offset, whence ); 
}

loff_t 
__llseek( int fd, loff_t offset, int whence) 
{
  return __lseek64(fd, offset, whence);
}

loff_t 
__llseek64( int fd, loff_t offset, int whence) 
{
  return __lseek64(fd, offset, whence);
}

#endif
