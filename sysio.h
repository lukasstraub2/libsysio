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

/*
 * Copyright (c) 2002 Cray Inc.
 *
 * The contents of this file is proprietary information of Cray Inc. 
 * and may not be disclosed without prior written consent.
 *
 * @(#)$Id: sysio.h,v 1.1 2003/02/22 16:19:34 lward Exp $
 */

/*
**      Copyright 1991-1996 Sandia Corporation. Under the terms of Contract
**      DE-AC04-94AL85000, there is a non-exclusive license for use of
**      this work by or on behalf of the U.S. Government.
**
**
**      NOTICE: The United States Government is granted for itself and
**      others acting on its behalf a paid-up, nonexclusive, irrevocable
**      worldwide license in this data to reproduce, prepare derivative
**      works, and perform publicly and display publicly. Beginning five
**      (5) years after, 1996, the United States Government is granted
**      for itself and others acting on its behalf a paid-up,
**      nonexclusive, irrevocable worldwide license in this s data to
**      reproduce, prepare derivative works, distribute copies to the
**      others to do so.
**
**      NEITHER THE UNITED STATES GOVERNMENT, NOR THE UNITED STATES
**      DEPARTMENT OF ENERGY, NOR SANDIA CORPORATION, NOR ANY OF THEIR
**      EMPLOYEES, MAKES ANY WARRANTY, EXPRESS OR IMPLIED, OR ASSUMES
**      ANY LEGAL LIABILITY OR RESPONSIBILITY FOR THE ACCURACY,
**      COMPLETENESS, OR USEFULNESS OF ANY INFORMATION, APPARATUS,
**      PRODUCT, OR PROCESS DISCLOSED, OR REPRESENTS THAT ITS USE WOULD
**      NOT INFRINGE PRIVATELY OWNED RIGHTS.
**
**      This software requires a validated license for export to country
**      groups QSTVWYZ under ECCN 4D01A as defined by the United States
**
*/

/*
 * System IO common information.
 */

#include <stdarg.h>

#ifndef _IOID_T_DEFINED
#define _IOID_T_DEFINED
/*
 * FIXME:
 *
 * This section about ioid_t and it's failure belong in <sys/types.h>
 */
typedef unsigned ioid_t;

#define IOID_FAIL			0
#endif

#if !defined(__IS_UNUSED) && defined(__GNUC__)
#define __IS_UNUSED	__attribute__ ((unused))
#else
#define __IS_UNUSED
#endif

#ifndef PATH_SEPARATOR
/*
 * Path separator.
 */
#define PATH_SEPARATOR			'/'
#endif

#ifndef MAX_SYMLINK
/*
 * Max recursion depth allowed when resoving symbolic links.
 */
#define MAX_SYMLINK			250
#endif

extern mode_t _sysio_umask;

extern int _sysio_init(void);

struct stat;
struct statvfs;
struct iovec;

/*
 * The following should be defined by the system includes, and probably are,
 * but it's not illegal to have multiple externs, so long as they are the
 * same. It helps when building the library in a standalone fashion.
 */
#if 0
extern int access(const char *path, int amode);
#endif
extern int chmod(const char *path, mode_t mode);
extern int chown(const char *path, uid_t owner, gid_t group);
extern int close(int d);
extern int dup(int oldfd);
extern int dup2(int oldfd, int newfd);
extern int fcntl(int fd, int cmd, ...);
extern int fstat(int fd, struct stat *buf);
extern int fsync(int fd);
extern int ftruncate(int fd, off_t length);
extern off_t lseek(int fd, off_t offset, int whence);
extern int lstat(const char *path, struct stat *buf);
extern int mkdir(const char *path, mode_t mode);
extern int open(const char *path, int flag, ...);
extern int creat(const char *path, mode_t mode);
extern int stat(const char *path, struct stat *buf);
extern int statvfs(const char *path, struct statvfs *buf);
extern int truncate(const char *path, off_t length);
extern int fstatvfs(int fd, struct statvfs *buf);
extern int rmdir(const char *path);
extern int symlink(const char *path1, const char *path2);
extern int unlink(const char *path);
extern int fdatasync(int fd);
extern int ioctl(int fd, unsigned long request, ...);
extern mode_t umask(mode_t mask);
extern int iodone(ioid_t ioid);
extern ssize_t iowait(ioid_t ioid);
extern int iodone(ioid_t ioid);
extern ioid_t ipreadv(int fd, const struct iovec *iov, size_t count,
		      off_t offset);
extern ioid_t ipread(int fd, void *buf, size_t count, off_t offset);
extern ssize_t preadv(int fd, const struct iovec *iov, size_t count,
		      off_t offset);
extern ssize_t pread(int fd, void *buf, size_t count, off_t offset);
extern ioid_t ireadv(int fd, const struct iovec *iov, int count);
extern ioid_t iread(int fd, void *buf, size_t count);
extern ssize_t readv(int fd, const struct iovec *iov, int count);
extern ssize_t read(int fd, void *buf, size_t count);
extern ioid_t ipwritev(int fd, const struct iovec *iov, size_t count,
		      off_t offset);
extern ioid_t ipwrite(int fd, const void *buf, size_t count, off_t offset);
extern ssize_t pwritev(int fd, const struct iovec *iov, size_t count,
		      off_t offset);
extern ssize_t pwrite(int fd, const void *buf, size_t count, off_t offset);
extern ioid_t iwritev(int fd, const struct iovec *iov, int count);
extern ioid_t iwrite(int fd, const void *buf, size_t count);
extern ssize_t writev(int fd, const struct iovec *iov, int count);
extern ssize_t write(int fd, const void *buf, size_t count);
