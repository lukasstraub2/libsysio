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
#include "sysio-symbols.h"

/*
 * Schedule asynchronous read of iovec at some file extent.
 */
static struct ioctx *
do_ixreadv(struct file *fil,
	   const struct iovec *iov, size_t count,
	   _SYSIO_OFF_T offset,
	   void (*fcompletio)(struct ioctx *, struct file *))
{
	struct inode *ino;
	int	err;
	struct ioctx *ioctx;

	if (fil->f_flags & O_WRONLY) {
		errno = EBADF;
		return IOID_FAIL;
	}

	ino = fil->f_ino;
	if (!ino) {
		/*
		 * Huh? It's dead.
		 */
		errno = EBADF;
		return NULL;
	}
	ioctx = _sysio_ioctx_new(fil->f_ino, iov, count, offset);
	if (!ioctx ||
	    (fcompletio &&
	     _sysio_ioctx_cb(ioctx,
			     (void (*)(struct ioctx *, void *))fcompletio,
			     fil) != 0)) {
		err = -ENOMEM;
		goto out;
	}
	err = ino->i_ops.inop_ipreadv(fil->f_ino, ioctx);
out:
	if (err) {
		if (ioctx) {
			ioctx->ioctx_cc = -1;
			ioctx->ioctx_errno = -err;
			_sysio_ioctx_complete(ioctx);
		}
		errno = -err;
		return NULL;
	}
	return ioctx;
}

/*
 * API interface to accomplish asynch read into iovec from given file offset.
 */
ioid_t
ipreadv(int fd, const struct iovec *iov, size_t count, _SYSIO_OFF_T offset)
{
	struct file *fil;
	struct ioctx *ioctxp;
	SYSIO_ENTER;

	fil = _sysio_fd_find(fd);
	if (!fil) {
		errno = -EBADF;
		SYSIO_LEAVE;
		return IOID_FAIL;
	}

	ioctxp = do_ixreadv(fil, iov, count, offset, NULL);
	SYSIO_LEAVE;
	return ioctxp ? ioctxp->ioctx_id : IOID_FAIL;
}

/*
 * API interface to accomplish asynch read into buf from given file offset.
 */
ioid_t
ipread(int fd, void *buf, size_t count, _SYSIO_OFF_T offset)
{
	struct iovec iov[1];

	iov[0].iov_base = buf;
	iov[0].iov_len = count;


	return ipreadv(fd, iov, 1, offset);
}

/*
 * API interface to accomplish read into iovec from given file offset.
 */
ssize_t
preadv(int fd, const struct iovec *iov, size_t count, _SYSIO_OFF_T offset)
{
	ioid_t	ioid;

	ioid = ipreadv(fd, iov, count, offset);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

/*
 * API interface to accomplish read into buf from given file offset.
 */
static ssize_t
_pread(int fd, void *buf, size_t count, _SYSIO_OFF_T offset)
{
	ioid_t	ioid;

	ioid = ipread(fd, buf, count, offset);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

#if _LARGEFILE64_SOURCE
#undef pread64
sysio_sym_weak_alias(_pread, pread64)

ssize_t
pread(int fd, void *buf, size_t count, off_t offset)
{

	return _pread(fd, buf, count, offset);
}
#else
#undef pread
#ifdef REDSTORM
#undef __libc_pread
sysio_sym_weak_alias(pread, __libc_pread)
#undef __libc_pread64
sysio_sym_weak_alias(pread64, __libc_pread64)
#endif

sysio_sym_weak_alias(_pread, pread)
#endif

/*
 * API interface to accomplish asynch read into iovec from current file offset.
 */
ioid_t
ireadv(int fd, const struct iovec *iov, int count)
{
	struct file *fil;
	struct ioctx *ioctxp;
	SYSIO_ENTER;

	fil = _sysio_fd_find(fd);
	if (!fil) {
		errno = -EBADF;
		SYSIO_LEAVE;
		return IOID_FAIL;
	}

	ioctxp = do_ixreadv(fil, iov, count, fil->f_pos, _sysio_fcompletio);
	if (!ioctxp) {
		SYSIO_LEAVE;
		return IOID_FAIL;
	}
	SYSIO_LEAVE;
	return ioctxp->ioctx_id;
}

/*
 * API interface to accomplish asynch read into buf from current file offset.
 */
ioid_t
iread(int fd, void *buf, size_t count)
{
	struct iovec iov[1];

	iov[0].iov_base = buf;
	iov[0].iov_len = count;

	return ireadv(fd, iov, 1);
}

ssize_t
readv(int fd, const struct iovec *iov, int count)
{
	ioid_t	ioid;

	ioid = ireadv(fd, iov, count);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

#ifdef BSD
#undef _readv
sysio_sym_weak_alias(readv, _readv)
#endif

#ifdef REDSTORM
#undef __libc_readv
sysio_sym_weak_alias(readv, __libc_readv)
#undef __readv
sysio_sym_weak_alias(readv, __readv)
#endif

ssize_t
read(int fd, void *buf, size_t count)
{
	ioid_t	ioid;

	ioid = iread(fd, buf, count);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

#ifdef __GLIBC__
#undef __read
sysio_sym_weak_alias(read, __read)
#endif

#ifdef REDSTORM
#undef __libc_read
sysio_sym_weak_alias(read, __libc_read)
#endif

#ifdef BSD
#undef _read
sysio_sym_weak_alias(read, _read)
#endif

#if _LARGEFILE64_SOURCE
#undef read64
sysio_sym_weak_alias(read, read64)
#endif

#ifdef notdef
int
read_list(int fd,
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
