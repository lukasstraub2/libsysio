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

#if defined(__linux__)
#define _BSD_SOURCE
#endif

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#ifndef REDSTORM
#include <getopt.h>
#endif
#include <errno.h>
#include <assert.h>
#include <sys/queue.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "sysio.h"
#include "mount.h"
#include "dev.h"

#include "stdfd.h"

#include "test.h"

/*
 * Test stdin/stdout/stderr
 *
 * Usage: test_stdfd [-a] [-m <fsname>] [-r <mntpath>] dir-path
 */

static const char *root_driver = DEFAULT_DRIVER;
static const char *mntpath = "/";
static unsigned mntflgs = 0;

#ifdef AUTOMOUNT_FILE_NAME
#define EXTRA_AUTOMOUNT_OPT	"a"
#else
#define EXTRA_AUTOMOUNT_OPT
#endif

const char *opts = EXTRA_AUTOMOUNT_OPT "m:r:";

static int statit(const char *);
static int stdfd_open(const char *, int, int);
static void usage(void);

int
main(int argc, char *const argv[])
{
	int	i;
	int	err;
	ssize_t	cc;
	static char buf[512];

	/*
	 * Parse command line arguments.
	 */
	while ((i = getopt(argc, argv, opts)) != -1)
		switch (i) {

#ifdef AUTOMOUNT_FILE_NAME
		case 'a':
			mntflgs |= MOUNT_F_AUTO;
			break;
#endif
		case 'm':
			root_driver = optarg;
			break;
		case 'r':
			mntpath = optarg;
			break;
		default:
			usage();
		}

	if (argc - optind != 1)
		usage();

#ifndef CPLANT_YOD
	/*
	 * Init sysio lib.
	 */
	_sysio_init();

	/*
	 * Init native file system driver and request mount of specified
	 * source directory.
	 */
	err = drv_init_all();
	if (err) {
		errno = -err;
		perror("drv_init_all");
		exit(1);
	}
	err = _sysio_mount_root(mntpath, root_driver, mntflgs, NULL);
	if (err) {
		errno = -err;
		perror("_sysio_mount_root");
		exit(1);
	}

	/*
	 * Make the test directory.
	 */
	if (mkdir(argv[optind], 0777) != 0) {
		perror(argv[optind]);
		exit(1);
	}

	/*
	 * change working dir to the test directory.
	 */
	if (chdir(argv[optind]) != 0) {
		perror(argv[optind]);
		exit(1);
	}

	err = 0;

	/*
	 * Create the 3 special files.
	 */
	if (mknod("stdin",
		  (S_IFCHR | 0444),
		  SYSIO_MKDEV(SYSIO_C_STDFD_MAJOR,
			  0)) != 0 ||
	    statit("stdin") != 0) {
		perror("stdin");
		err = 1;
		goto out;
	}
	if (mknod("stdout",
		  (S_IFCHR | 0222),
		  SYSIO_MKDEV(SYSIO_C_STDFD_MAJOR,
			  1)) != 0 ||
	    statit("stdout") != 0) {
		perror("stdin");
		err = 1;
		goto out;
	}
	if (mknod("stderr",
		  (S_IFCHR | 0222),
		  SYSIO_MKDEV(SYSIO_C_STDFD_MAJOR,
			  2)) != 0 ||
	    statit("stderr") != 0) {
		perror("stdin");
		err = 1;
		goto out;
	}

	/*
	 * Open them.
	 */
	if (stdfd_open("stdin", O_RDONLY, STDIN_FILENO) != 0 ||
	    stdfd_open("stdout", O_WRONLY, STDOUT_FILENO) != 0 ||
	    stdfd_open("stderr", O_WRONLY, STDERR_FILENO) != 0) {
		err = 1;
		goto out;
	}

#endif
	/*
	 * Read from stdin, write to stdout and stderr.
	 */
	cc = read(STDIN_FILENO, buf, sizeof(buf));
	if (cc < 0) {
		perror("stdin");
		err = 1;
		goto out;
	}
	if (!cc)
		goto out;
	if (write(STDOUT_FILENO, buf, cc) < 0) {
		perror("stdout");
		err = 1;
		goto out;
	}
	if (write(STDERR_FILENO, buf, cc) < 0) {
		perror("stdout");
		err = 1;
		goto out;
	}

	/*
	 * Clean up.
	 */
out:
#ifndef CPLANT_YOD
	_sysio_shutdown();
#endif
	return 0;
}

static int
statit(const char *path)
{
	int	err;
	struct stat stbuf;
	char	t;

	/*
	 * Get file attrs.
	 */
	err = stat(path, &stbuf);
	if (err) {
		perror(path);
		return -1;
	}

	/*
	 * Get readable representation of file type.
	 */
	if (S_ISDIR(stbuf.st_mode))
		t = 'd';
	else if (S_ISCHR(stbuf.st_mode))
		t = 'c';
	else if (S_ISBLK(stbuf.st_mode))
		t = 'b';
	else if (S_ISREG(stbuf.st_mode))
		t = 'f';
#ifdef S_ISFIFO
	else if (S_ISFIFO(stbuf.st_mode))
		t = 'p';
#endif
#ifdef S_ISLNK
	else if (S_ISLNK(stbuf.st_mode))
		t = 'S';
#endif
#ifdef S_ISSOCK
	else if (S_ISSOCK(stbuf.st_mode))
		t = 's';
#endif
#ifdef S_TYPEISMQ
	else if (S_TYPEISMQ(&stbuf))
		t = 'q';
#endif
#ifdef S_TYPEISSEM
	else if (S_TYPEISSEM(&stbuf))
		t = 'M';
#endif
#ifdef S_TYPEISSHM
	else if (S_TYPEISSHM(&stbuf))
		t = 'm';
#endif
	else
		t = '?';

	/*
	 * Print path and type.
	 */
	(void )printf("%s: %c\n", path, t);

	return 0;
}

static int
stdfd_open(const char *path, int flags, int fileno)
{
	int	fd;

	fd = open(path, flags);
	if (fd < 0) {
		perror(path);
		return -1;
	}
	if (fd == fileno)
		return 0;
	if (dup2(fd, fileno) != 0) {
		perror(path);
		(void )close(fd);
		return -1;
	}

	return 0;
}

static void
usage()
{

	(void )fprintf(stderr,
		       "Usage: test_stdfd [-a] [-m <driver>] [-r <mntpath>]"
		       " <path>\n");

	exit(1);
}
