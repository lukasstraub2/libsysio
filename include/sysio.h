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
 * System IO common information.
 */

#include <limits.h>
#include <stdarg.h>

#ifndef _IOID_T_DEFINED
#define _IOID_T_DEFINED
/*
 * FIXME:
 *
 * This section about ioid_t and it's failure belong in <sys/types.h>
 */
typedef void *ioid_t;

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

#ifndef _LARGEFILE64_SOURCE
/*
 * Not glibc I guess. Define this ourselves.
 */
#define _LARGEFILE64_SOURCE		0
#endif

/*
 * Define internal file-offset type and it's maximum value.
 */
#if _LARGEFILE64_SOURCE
#define _SYSIO_OFF_T			off64_t
#ifdef LLONG_MAX
#define _SYSIO_OFF_T_MAX		(LLONG_MAX)
#else
/*
 * Don't have LLONG_MAX before C99. We'll need to define it ourselves.
 */
#define _SYSIO_OFF_T_MAX		(9223372036854775807LL)
#endif
#else
#define _SYSIO_OFF_T			off_t
#define _SYSIO_OFF_T_MAX		LONG_MAX
#endif

/*
 * Internally, all directory entries are carried in the 64-bit capable
 * structure.
 */
#if _LARGEFILE64_SOURCE
#define intnl_dirent dirent64
#else
#define intnl_dirent dirent
#endif
struct dirent;

/*
 * Internally, all file status is carried in the 64-bit capable
 * structure.
 */
#if _LARGEFILE64_SOURCE
#define intnl_stat stat64
#else
#define intnl_stat stat
#endif
struct stat;

#ifdef _HAVE_STATVFS
#if _LARGEFILE64_SOURCE
#define intnl_statvfs statvfs64
#else
#define intnl_statvfs statvfs
#define INTNL_STATVFS_IS_NATURAL	1
#endif
struct statvfs;
struct intnl_statvfs;
#endif

/*
 * Internally, all file status is carried in the 64-bit capable
 * structure.
 */
#if _LARGEFILE64_SOURCE
#define intnl_xtvec xtvec64
#else
#define intnl_xtvec xtvec
#endif
struct intnl_xtvec;

struct iovec;

struct utimbuf;

struct intnl_stat;

struct pnode;

extern struct pnode *_sysio_cwd;

extern mode_t _sysio_umask;

extern int _sysio_init(void);
extern void _sysio_shutdown(void);
extern int _sysio_boot(const char *buf);

/*
 * The following should be defined by the system includes, and probably are,
 * but it's not illegal to have multiple externs, so long as they are the
 * same. It helps when building the library in a standalone fashion.
 */
extern int access(const char *path, int amode);
extern int chdir(const char *path);
extern int chmod(const char *path, mode_t mode);
extern int fchmod(int fd, mode_t mode);
extern int chown(const char *path, uid_t owner, gid_t group);
extern int fchown(int fd, uid_t owner, gid_t group);
extern int close(int d);
extern int dup(int oldfd);
extern int dup2(int oldfd, int newfd);
extern int fcntl(int fd, int cmd, ...);
extern int fstat(int fd, struct stat *buf);
extern int fsync(int fd);
extern char *getcwd(char *buf, size_t size);
extern off_t lseek(int fd, off_t offset, int whence);
#if _LARGEFILE64_SOURCE
extern off64_t lseek64(int fd, off64_t offset, int whence);
#endif
extern int lstat(const char *path, struct stat *buf);
#if defined(BSD) || defined(REDSTORM)
extern int getdirentries(int fd, char *buf, int nbytes , long *basep);
#else
extern ssize_t getdirentries(int fd, char *buf, size_t nbytes, off_t *basep);
#if _LARGEFILE64_SOURCE
extern ssize_t getdirentries64(int fd,
			       char *buf,
			       size_t nbytes,
			       off64_t *basep);
#endif
#endif
extern int mkdir(const char *path, mode_t mode);
extern int open(const char *path, int flag, ...);
#if _LARGEFILE64_SOURCE
extern int open64(const char *path, int flag, ...);
#endif
extern int creat(const char *path, mode_t mode);
#if _LARGEFILE64_SOURCE
extern int creat64(const char *path, mode_t mode);
#endif
extern int stat(const char *path, struct stat *buf);
#if _LARGEFILE64_SOURCE
extern int stat64(const char *path, struct stat64 *buf);
#endif
#ifdef _HAVE_STATVFS
extern int statvfs(const char *path, struct statvfs *buf);
#if _LARGEFILE64_SOURCE
extern int statvfs64(const char *path, struct statvfs64 *buf);
#endif
extern int fstatvfs(int fd, struct statvfs *buf);
#if _LARGEFILE64_SOURCE
extern int fstatvfs64(int fd, struct statvfs64 *buf);
#endif
#endif
extern int truncate(const char *path, off_t length);
#if _LARGEFILE64_SOURCE
extern int truncate64(const char *path, off64_t length);
#endif
extern int ftruncate(int fd, off_t length);
#if _LARGEFILE64_SOURCE
extern int ftruncate64(int fd, off64_t length);
#endif
extern int rmdir(const char *path);
extern int symlink(const char *path1, const char *path2);
extern int link(const char *oldpath, const char *newpath);
extern int unlink(const char *path);
extern int rename(const char *oldpath, const char *newpath);
extern int fdatasync(int fd);
extern int ioctl(int fd, unsigned long request, ...);
extern mode_t umask(mode_t mask);
extern int iodone(ioid_t ioid);
extern ssize_t iowait(ioid_t ioid);
extern int iodone(ioid_t ioid);
extern ioid_t ipreadv(int fd, const struct iovec *iov, size_t count,
		      off_t offset);
#if _LARGEFILE64_SOURCE
extern ioid_t ipread64v(int fd, const struct iovec *iov, size_t count,
			off64_t offset);
#endif
extern ioid_t ipread(int fd, void *buf, size_t count, off_t offset);
#if _LARGEFILE64_SOURCE
extern ioid_t ipread64(int fd, void *buf, size_t count, off64_t offset);
#endif
extern ssize_t preadv(int fd, const struct iovec *iov, size_t count,
		      off_t offset);
#if _LARGEFILE64_SOURCE
extern ssize_t pread64v(int fd, const struct iovec *iov, size_t count,
			off64_t offset);
#endif
extern ssize_t pread(int fd, void *buf, size_t count, off_t offset);
#if _LARGEFILE64_SOURCE
extern ssize_t pread64(int fd, void *buf, size_t count, off64_t offset);
#endif
extern ioid_t ireadv(int fd, const struct iovec *iov, int count);
extern ioid_t iread(int fd, void *buf, size_t count);
extern ssize_t readv(int fd, const struct iovec *iov, int count);
extern ssize_t read(int fd, void *buf, size_t count);
extern ioid_t ipwritev(int fd, const struct iovec *iov, size_t count,
		       off_t offset);
#if _LARGEFILE64_SOURCE
extern ioid_t ipwrite64v(int fd, const struct iovec *iov, size_t count,
			 off64_t offset);
#endif
extern ioid_t ipwrite(int fd, const void *buf, size_t count, off_t offset);
#if _LARGEFILE64_SOURCE
extern ioid_t ipwrite64(int fd, const void *buf, size_t count, off64_t offset);
#endif
extern ssize_t pwritev(int fd, const struct iovec *iov, size_t count,
		       off_t offset);
#if _LARGEFILE64_SOURCE
extern ssize_t pwrite64v(int fd, const struct iovec *iov, size_t count,
			 off64_t offset);
#endif
extern ssize_t pwrite(int fd, const void *buf, size_t count, off_t offset);
#if _LARGEFILE64_SOURCE
extern ssize_t pwrite64(int fd, const void *buf, size_t count, off64_t offset);
#endif
extern ioid_t iwritev(int fd, const struct iovec *iov, int count);
extern ioid_t iwrite(int fd, const void *buf, size_t count);
extern ssize_t writev(int fd, const struct iovec *iov, int count);
extern ssize_t write(int fd, const void *buf, size_t count);
extern int mknod(const char *path, mode_t mode, dev_t dev);
extern int utime(const char *path, const struct utimbuf *buf);
extern int mount(const char *source, const char *target,
		 const char *filesystemtype,
		 unsigned long mountflags,
		 const void *data);
extern int umount(const char *target);

/* for debugging */
#if 1
#define ASSERT(cond)							\
	if (!(cond)) {							\
		printf("ASSERTION(" #cond ") failed: " __FILE__ ":"	\
			__FUNCTION__ ":%d\n", __LINE__);		\
		abort();						\
	}

#define ERROR(fmt, a...)						\
	do {								\
		printf("ERROR(" __FILE__ ":%d):" fmt, __LINE__, ##a);	\
	while(0)

#else
#define ERROR(fmt) 	do{}while(0)
#define ASSERT		do{}while(0)
#endif

/* syscall enter/leave hook functions  */
#if 1
#define SYSIO_ENTER
#define SYSIO_LEAVE

#else
extern void _sysio_sysenter();
extern void _sysio_sysleave();

#define SYSIO_ENTER							\
	do {								\
		_sysio_sysenter();					\
	} while(0)

#define SYSIO_LEAVE							\
	do {								\
		_sysio_sysleave();					\
	} while(0)
#endif
