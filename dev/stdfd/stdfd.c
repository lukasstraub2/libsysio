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

#ifdef __linux__
#define _BSD_SOURCE
#endif

#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/uio.h>
#include <sys/types.h>
#include <sys/queue.h>

#include "sysio.h"
#include "inode.h"
#include "dev.h"

#include "stdfd.h"

#ifdef REDSTORM
#include <catamount/syscall.h>				/* ! in sys include? */
#endif

#ifdef CPLANT_YOD
#include <sys/statfs.h>
#include "cplant-yod.h"
#define dowrite(f, b, n) write_yod(f, b, n)
#define doread(f, b, n) read_yod(f, b, n)
#else
#define dowrite(f, b, n) syscall(SYS_write, f, b, n)
#define doread(f, b, n) syscall(SYS_read, f, b, n)
#endif

/*
 * Pre-opened standard file descriptors driver.
 */

static int stdfd_open(struct pnode *pno, int flags, mode_t mode);
static int stdfd_close(struct inode *ino);
static int stdfd_ipreadv(struct inode *ino,
			 struct io_arguments *ioargs,
			 struct ioctx **ioctxp);
static int stdfd_ipwritev(struct inode *ino,
			  struct io_arguments *ioargs,
			  struct ioctx **ioctxp);
static int stdfd_iodone(struct ioctx *ioctx);
static int stdfd_datasync(struct inode *ino);
static int stdfd_ioctl(struct inode *ino,
		       unsigned long int request,
		       va_list ap);

int
_sysio_stdfd_init()
{
	struct inode_ops stdfd_operations;

	stdfd_operations = _sysio_nodev_ops;
	stdfd_operations.inop_open = stdfd_open;
	stdfd_operations.inop_close = stdfd_close;
	stdfd_operations.inop_ipreadv = stdfd_ipreadv;
	stdfd_operations.inop_ipwritev = stdfd_ipwritev;
	stdfd_operations.inop_iodone = stdfd_iodone;
	stdfd_operations.inop_datasync = stdfd_datasync;
	stdfd_operations.inop_ioctl = stdfd_ioctl;

	return _sysio_char_dev_register(SYSIO_C_STDFD_MAJOR,
					"stdfd",
					&stdfd_operations);
}

static int
stdfd_open(struct pnode *pno __IS_UNUSED,
	   int flags __IS_UNUSED,
	   mode_t mode __IS_UNUSED)
{

	return 0;
}

static int
stdfd_close(struct inode *ino __IS_UNUSED)
{

	return 0;
}

static int
doio(ssize_t (*f)(int, char *, size_t),
     struct inode *ino,
     struct io_arguments *ioargs,
     struct ioctx **ioctxp)
{
	struct ioctx *ioctx;
	const struct iovec *iov;
	size_t	n;
	ssize_t	cc = 0;

	ioctx = _sysio_ioctx_new(ino, ioargs);
	if (!ioctx)
		return -ENOMEM;

	iov = ioctx->ioctx_iovec;
	for (n = ioctx->ioctx_iovlen, iov = ioctx->ioctx_iovec;
	     n--;
	     iov++) {
		if (!iov->iov_len)
			continue;
		cc =
		    (*f)(SYSIO_MINOR_DEV(ino->i_rdev),
			 iov->iov_base,
			 iov->iov_len);
		if (cc <= 0)
			break;
		ioctx->ioctx_cc += cc;
	}
	if (cc < 0 && !ioctx->ioctx_cc) {
		ioctx->ioctx_cc = -1;
		ioctx->ioctx_errno = -cc;
	}

	*ioctxp = ioctx;
	return 0;
}

static ssize_t
stdfd_read(int fd, char *buf, size_t nbytes)
{

	return doread(fd, buf, nbytes);
}

static int
stdfd_ipreadv(struct inode *ino,
	      struct io_arguments *ioargs,
	      struct ioctx **ioctxp)
{

	return doio(stdfd_read, ino, ioargs, ioctxp);
}

static ssize_t
stdfd_write(int fd,
	    const char *buf,
	    size_t nbytes)
{

	return dowrite(fd, buf, nbytes);
}

static int
stdfd_ipwritev(struct inode *ino,
	       struct io_arguments *ioargs,
	       struct ioctx **ioctxp)
{

	return doio((ssize_t (*)(int, char *, size_t))stdfd_write,
		    ino,
		    ioargs,
		    ioctxp);
}

static int
stdfd_iodone(struct ioctx *iocp __IS_UNUSED)
{

	/*
	 * It's always done in this driver. It completed when posted.
	 */
	return 1;
}

static int
stdfd_datasync(struct inode *ino __IS_UNUSED)
{

	/*
	 * We don't buffer, so nothing to do.
	 */
	return 0;
}

static int
stdfd_ioctl(struct inode *ino __IS_UNUSED,
	    unsigned long int request __IS_UNUSED,
	    va_list ap __IS_UNUSED)
{

	return -ENOTTY;
}
