#ifdef __GNUC__
#include <alloca.h>
#else
#include <stdlib.h>
#endif
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/queue.h>

#include "sysio.h"
#include "inode.h"
#include "file.h"

#include "sysio-symbols.h"

#ifndef __GNUC__
#define __restrict
#endif

ssize_t
getdirentries64(int fd, char *buf, size_t nbytes, off64_t * __restrict basep)
{
	struct file *fil;
	ssize_t	cc;

	fil = _sysio_fd_find(fd);
	if (!(fil && fil->f_ino)) {
		errno = EBADF;
		return -1;
	}

	cc =
	    (*fil->f_ino->i_ops.inop_getdirentries)(fil->f_ino,
						    buf,
						    nbytes,
						    basep);
	if (cc < 0) {
		errno = -cc;
		return -1;
	}

	return cc;
}

#ifndef DIRENT64_IS_NATURAL

#ifndef EOVERFLOW
#define EOVERFLOW	ERANGE
#endif

#ifdef _DIRENT_HAVE_D_NAMLEN
#define _namlen(dp)	((dp)->d_namlen)
#else
#define _namlen(dp)	(strlen((dp)->d_name))
#endif

ssize_t
getdirentries(int fd, char *buf, size_t nbytes, off_t * __restrict basep)
{
	size_t inbytes;
	void	*ibuf;
	off64_t	ibase;
	ssize_t	cc;
	struct dirent *dp, *nxtdp;
	struct dirent64 *od64p = NULL, *d64p = NULL;
	size_t	n;
	size_t	reclen;
	char	*cp;

#define _dbaselen	((size_t )&((struct dirent *)0)->d_name[0])
#ifdef __GNUC__
#define _dreclen(namlen) \
	((_dbaselen + (namlen) + __alignof__ (struct dirent)) & \
	 ~(__alignof__ (struct dirent) - 1))
#define _fast_alloc(n)	alloca(n)
#define _fast_free(p)
#else /* !defined(__GNUC__) */
#define _dreclen(namelen) \
	(_rndup(_dbaselen + (namlen) + 1, sizeof(unsigned long long))
#define _fast_alloc(n)	malloc(n)
#define _fast_free(p)	free(p)
#endif

	inbytes = nbytes;
	if (inbytes > 8 * 1024) {
		/*
		 * Limit stack use.
		 */
		inbytes = 8 * 1024;
	}
	ibuf = _fast_alloc(inbytes);
	if (!ibuf) {
		errno = ENOMEM;
		return -1;
	}

	dp = (struct dirent *)buf;

	ibase = *basep;
	cc = getdirentries64(fd, ibuf, inbytes, &ibase);
	if (cc < 0) {
		cc = -errno;
		goto out;
	}
	*basep = (off_t )ibase;
	if (sizeof(*basep) != sizeof(ibase) && *basep != ibase) {
		cc = -EOVERFLOW;
		goto out;
	}

	od64p = NULL;
	d64p = ibuf;
	for (;;) {
		if (!cc)
			break;
#ifdef HAVE_D_NAMLEN
		n = d64p->d_namlen;
#else
		n = strlen(d64p->d_name);
#endif
		reclen = _dreclen(n);
		if (reclen >= nbytes)
			break;
		dp->d_ino = (ino_t )d64p->d_ino;
		dp->d_off = (off_t )d64p->d_off;
		if ((sizeof(dp->d_ino) != sizeof(d64p->d_ino) &&
		     dp->d_ino != d64p->d_ino) &&
		    (sizeof(dp->d_off) != sizeof(d64p->d_off) &&
		     dp->d_off != d64p->d_off)) {
			cc = -EOVERFLOW;
			break;
		}
		dp->d_type = d64p->d_type;
		dp->d_reclen = reclen;
		nxtdp = (void *)dp + dp->d_reclen;
		(void )memcpy(dp->d_name, d64p->d_name, n);
		for (cp = dp->d_name + n; cp < (char *)nxtdp; *cp++ = '\0')
			;
		cc -= d64p->d_reclen;
		od64p = d64p;
		d64p = (void *)d64p + d64p->d_reclen;
		nbytes -= reclen;
		dp = nxtdp;
	}

out:
	_fast_free(ibuf);

	if (dp == (struct dirent *)buf && cc < 0) {
		errno = (int )-cc;
		return -1;
	}
	cc = (char *)dp - buf;
	if (cc)
		*basep = od64p->d_off;
	return cc;

#ifdef __GNUC__
#undef _fast_alloc
#undef _fast_free
#endif
#undef _dreclen
#undef _dbaselen
}
#else /* !defined(DIRENT64_IS_NATURAL) */
sysio_sym_strong_alias(getdirentries64, getdirentries)
#endif

