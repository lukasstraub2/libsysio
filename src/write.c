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

#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/uio.h>
#include <sys/queue.h>

#include "sysio.h"
#include "file.h"
#include "inode.h"
#include "fs.h"
#include "mount.h"

/*
 * Schedule asynchronous write of iovec at some file extent.
 */
static struct ioctx *
do_ixwritev(struct file *fil,
	   const struct iovec *iov, size_t count,
	   off_t offset,
	   void (*fcompletio)(struct ioctx *))
{
	struct inode *ino;
	int	err;
	struct io_arguments ioarguments;
	struct ioctx *ioctx;

	if (!(fil->f_flags & (O_WRONLY|O_RDWR))) {
		errno = EBADF;
		return IOID_FAIL;
	}

	ino = fil->f_ino;
	if (!ino) {
		/*
		 * Huh? It's dead.
		 */
		errno = -EBADF;
		return NULL;
	}
	if (IS_RDONLY(NULL, ino)) {
		errno = -EROFS;
		return NULL;
	}
	IOARG_INIT(&ioarguments,
		   iov, count,
		   offset,
		   (void (*)(void *))fcompletio, fil);
	err = ino->i_ops.inop_ipwritev(fil->f_ino, &ioarguments, &ioctx);
	if (err) {
		errno = -err;
		return NULL;
	}
	return ioctx;
}

/*
 * API interface to accomplish asynch write from iovec at given file offset.
 */
ioid_t
ipwritev(int fd, const struct iovec *iov, size_t count, off_t offset)
{
	struct file *fil;
	struct ioctx *ioctxp;

	fil = _sysio_fd_find(fd);
	if (!fil) {
		errno = -EBADF;
		return IOID_FAIL;
	}

	ioctxp = do_ixwritev(fil, iov, count, offset, NULL);
	return ioctxp ? ioctxp->ioctx_id : IOID_FAIL;
}

/*
 * API interface to accomplish asynch write from buf from given file offset.
 */
ioid_t
ipwrite(int fd, const void *buf, size_t count, off_t offset)
{
	struct iovec iov[1];

	iov[0].iov_base = (void *)buf;
	iov[0].iov_len = count;


	return ipwritev(fd, iov, 1, offset);
}

/*
 * API interface to accomplish write from iovec at given file offset.
 */
ssize_t
pwritev(int fd, const struct iovec *iov, size_t count, off_t offset)
{
	ioid_t	ioid;

	ioid = ipwritev(fd, iov, count, offset);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

/*
 * API interface to accomplish write from buf from given file offset.
 */
ssize_t
pwrite(int fd, const void *buf, size_t count, off_t offset)
{
	ioid_t	ioid;

	ioid = ipwrite(fd, buf, count, offset);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

/*
 * API interface to accomplish asynch write from iovec at current file offset.
 */
ioid_t
iwritev(int fd, const struct iovec *iov, int count)
{
	struct file *fil;
	struct ioctx *ioctxp;

	fil = _sysio_fd_find(fd);
	if (!fil) {
		errno = -EBADF;
		return IOID_FAIL;
	}

	ioctxp = do_ixwritev(fil, iov, count, fil->f_pos, _sysio_fcompletio);
	if (!ioctxp)
		return IOID_FAIL;
	return ioctxp->ioctx_id;
}

/*
 * API interface to accomplish asynch write from buf at current file offset.
 */
ioid_t
iwrite(int fd, const void *buf, size_t count)
{
	struct iovec iov[1];

	iov[0].iov_base = (void *)buf;
	iov[0].iov_len = count;

	return iwritev(fd, iov, 1);
}

ssize_t
writev(int fd, const struct iovec *iov, int count)
{
	ioid_t	ioid;

	ioid = iwritev(fd, iov, count);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

ssize_t
write(int fd, const void *buf, size_t count)
{
	ioid_t	ioid;

	ioid = iwrite(fd, buf, count);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

#ifdef notdef
int
write_list(int fd,
	  int mem_list_count,
	  char *mem_offsets[],
	  int mem_lengths[],
	  int file_list_count,
	  int64_t file_offsets[],
	  int32_t file_lengths[])
{
	errno = ENOSYS;
	return -1;
}
#endif

#if defined(__GLIBC__) && defined(ALPHA_LINUX)
ssize_t
__write(int fd, const void *buf, size_t count)
{
        return write(fd, buf, count);
}

ssize_t
__writev(int fd, const struct iovec *iov, int count)
{
	return writev(fd, iov, count);
}
#endif

