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
 * Schedule asynchronous write of iovec at some file extent.
 */
static struct ioctx *
do_ixwritev(struct file *fil,
	    const struct iovec *iov, size_t count,
	    _SYSIO_OFF_T offset,
	    void (*fcompletio)(struct ioctx *, struct file *))
{
	struct inode *ino;
	int	err;
	struct ioctx *ioctx;

	if (fil->f_flags & O_RDONLY) {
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
	err = ino->i_ops.inop_ipwritev(fil->f_ino, ioctx);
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
 * API interface to accomplish asynch write into iovec from given file offset.
 */
ioid_t
ipwritev(int fd, const struct iovec *iov, size_t count, _SYSIO_OFF_T offset)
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

	ioctxp = do_ixwritev(fil, iov, count, offset, NULL);
	SYSIO_LEAVE;
	return ioctxp ? ioctxp->ioctx_id : IOID_FAIL;
}

/*
 * API interface to accomplish asynch write into buf from given file offset.
 */
ioid_t
ipwrite(int fd, const void *buf, size_t count, _SYSIO_OFF_T offset)
{
	struct iovec iov[1];

	iov[0].iov_base = (void *)buf;
	iov[0].iov_len = count;


	return ipwritev(fd, iov, 1, offset);
}

/*
 * API interface to accomplish write into iovec from given file offset.
 */
ssize_t
pwritev(int fd, const struct iovec *iov, size_t count, _SYSIO_OFF_T offset)
{
	ioid_t	ioid;

	ioid = ipwritev(fd, iov, count, offset);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

/*
 * API interface to accomplish write into buf from given file offset.
 */
static ssize_t
_pwrite(int fd, const void *buf, size_t count, _SYSIO_OFF_T offset)
{
	ioid_t	ioid;

	ioid = ipwrite(fd, buf, count, offset);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

#if _LARGEFILE64_SOURCE
#undef pwrite64
sysio_sym_weak_alias(_pwrite, pwrite64)

ssize_t
pwrite(int fd, const void *buf, size_t count, off_t offset)
{

	return _pwrite(fd, buf, count, offset);
}
#else
#undef pwrite
#ifdef REDSTORM
#undef __libc_pwrite
sysio_sym_weak_alias(pwrite, __libc_pwrite)
#undef __libc_pwrite64
sysio_sym_weak_alias(pwrite, __libc_pwrite64)
#undef __pwrite
sysio_sym_weak_alias(pwrite, __pwrite)
#undef __pwrite64
sysio_sym_weak_alias(pwrite, __pwrite64)
#endif

sysio_sym_weak_alias(_pwrite, pwrite)
#endif

/*
 * API interface to accomplish asynch write into iovec from current file offset.
 */
ioid_t
iwritev(int fd, const struct iovec *iov, int count)
{
	struct file *fil;
	struct ioctx *ioctxp;
	SYSIO_ENTER;

	fil = _sysio_fd_find(fd);
	if (!fil) {
		errno = EBADF;
		SYSIO_LEAVE;
		return IOID_FAIL;
	}

	ioctxp = do_ixwritev(fil, iov, count, fil->f_pos, _sysio_fcompletio);
	if (!ioctxp) {
		SYSIO_LEAVE;
		return IOID_FAIL;
	}
	SYSIO_LEAVE;
	return ioctxp->ioctx_id;
}

/*
 * API interface to accomplish asynch write into buf from current file offset.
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

#ifdef BSD
#undef _writev
sysio_sym_weak_alias(writev, _writev)
#endif

#ifdef REDSTORM
#undef __libc_writev
sysio_sym_weak_alias(writev, __libc_writev)
#undef __writev
sysio_sym_weak_alias(writev, __writev)
#endif

ssize_t
write(int fd, const void *buf, size_t count)
{
	ioid_t	ioid;

	ioid = iwrite(fd, buf, count);
	if (ioid == IOID_FAIL)
		return -1;
	return iowait(ioid);
}

#ifdef __GLIBC__
#undef __write
sysio_sym_weak_alias(write, __write)
#endif

#ifdef REDSTORM
#undef __libc_write
sysio_sym_weak_alias(write, __libc_write)
#endif

#ifdef BSD
#undef _write
sysio_sym_weak_alias(write, _write)
#endif

#if _LARGEFILE64_SOURCE
#undef write64
sysio_sym_weak_alias(write, write64)
#endif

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
