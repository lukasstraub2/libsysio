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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef REDSTORM
#include <getopt.h>
#else
#include <unistd.h>
#endif
#include <errno.h>
#include <assert.h>

#include <sys/queue.h>
#include <sys/types.h>

#include "sysio.h"
#include "mount.h"

#include "test.h"

/*
 * Assemble mounts.
 *
 * Usage: test_mounts [-a] [-m <fsname>] [-r <mntpath>] [<mntspec> ...]
 *
 * Where <mntspec> is:
 * 	<fstype>:<source>[\t ]+[[opt][,opt]...][\t ]+<target>
 *
 * Without any path arguments, the program reads from standard-in, dealing with
 * each line as an absolute or relative path until EOF.
 */

static int mountit(const char *arg);
static void usage(void);

static const char *root_driver = DEFAULT_DRIVER;
static const char *mntpath = "/";
static unsigned mntflgs = 0;

int
main(int argc, char *const argv[])
{
	int	i;
	int	err;
	int	n;

	/*
	 * Parse command line arguments.
	 */
	while ((i = getopt(argc, argv, "m:r:")) != -1)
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
#endif

	n = argc - optind;

	/*
	 * Try path(s) listed on command-line.
	 */
	while (optind < argc) {
		const char *arg;

		arg = argv[optind++];
		(void )mountit(arg);
	}

	/*
	 * If no command-line arguments, read from stdin until EOF.
	 */
	if (!n) {
		int	doflush;
		static char buf[4096];
		size_t	len;
		char	*cp;
		char	c;

		doflush = 0;
		while (fgets(buf, sizeof(buf), stdin) != NULL) {
			len = strlen(buf);
			cp = buf + len - 1;
			c = *cp;
			*cp = '\0';
			if (!doflush)
				mountit(buf);
			doflush = c == '\n' ? 0 : 1;
		}
	}

#ifndef CPLANT_YOD
	/*
	 * Clean up.
	 */
	_sysio_shutdown();
#endif

	return 0;
}

#if 0
static int
mkargvec(const char *arg, char ***argv)
{
	size_t	len;
	char	*buf;
	char	*dcp;
	const char *scp;
	int	ac;
	char	**av;
	size_t	avlen;

	len = strlen(arg);
	buf = malloc(len + 1);
	if (!buf)
		goto error;
	dcp = buf;
	scp = arg;
	ac = 0;
	avlen = 0;
	av = NULL;
	while (*scp) {
		while (*scp == ' ' || *scp == '\t')
			scp++;
		if (!*scp)
			break;
		if ((unsigned )ac + 1 >= avlen) {
			void	*p;

			avlen++;
			avlen *= 2;
			p = realloc(av, avlen * sizeof(char *));
			if (!p)
				goto error;
			av = p;
		}
		av[ac] = dcp;
		for (;;) {
			*dcp++ = *scp++;
			if (!*scp || *scp == ' ' || *scp == '\t')
				break;
		}
		if (av[ac] == dcp)
			continue;
		*dcp++ = '\0';
		ac++;
	}
	av[ac] = NULL;

	*argv = av;
	return ac;
error:
	if (buf)
		free(buf);
	if (av)
		free(av);
	return -1;
}

static void
killargvec(char *const *argv)
{

	free((char *)*argv);
	free((char **)argv);
}
#endif

#if 0
static int
mountit(const char *arg)
{
	int	err;
	char	*fstype;
	char	*data;
	char	**argv;
	int	ooptind;
	int	argc;
	char	*cp;
	char	*s;
	char	*source, *target;
	int	i;
	size_t	len;

	err = 0;
	fstype = NULL;
	data = NULL;
	argv = NULL;

	/*
	 * Get type.
	 */
	cp = strchr(arg, ':');
	if (!cp) {
		(void )fprintf(stderr,
			       "%s: missing semi-colon for type\n",
			       arg);
		return -1;
	}
	fstype = malloc(cp - arg + 1);
	if (!fstype) {
		perror("malloc");
		err = -1;
		goto out;
	}
	(void )strncpy(fstype, arg, cp - arg);
	*(fstype + (cp - arg)) = '\0';
	s = cp + 1;

	/*
	 * Alloc buffer for mount data.
	 */
	data = malloc(cp - arg + 1);
	if (!data) {
		perror("data");
		err = -1;
		goto out;
	}

	/*
	 * Create argv to parse options.
	 */
	argc = mkargvec(s, &argv);
	if (argc < 0) {
		err = -1;
		goto out;
	}

	/*
	 * First member is source.
	 */
	if (argc < 1) {
		(void )fprintf(stderr,
			       "%s: Missing source specification\n",
			       arg);
		err = -1;
		goto out;
	}
	source = argv[0];

	/*
	 * Parse the rest.
	 */
	cp = data;
	optind = 0;
	while ((i = getopt(argc, argv, "o:")) != -1)
		switch (i) {

		case 'o':
			len = strlen(optarg);
			(void)strncpy(cp, optarg, len);
			cp += len;
			*cp++ = ',';
			break;
		default:
			(void )fprintf(stderr,
				       "%s: Unknown option in mount spec\n",
				       arg);
			err = -1;
			goto out;
		}
	if (cp != data)
		cp--;
	*cp = '\0';

	/*
	 * Get target.
	 */
	printf("%d %d %d\n", argc, optind, argc - optind);
	if (!(argc - optind)) {
		(void )fprintf(stderr,
			       "%s: Missing target in mount spec\n",
			       arg);
		err = -1;
		goto out;
	}
	target = argv[optind++];

	if (argc - optind) {
		(void )fprintf(stderr, "%s: Bad mount spec\n", arg);
		err = -1;
		goto out;
	}

	err = mount(source, target, fstype, 0, data);
	if (err)
		perror(arg);
out:
	if (fstype)
		free(fstype);
	if (data)
		free(data);
	if (argv)
		killargvec(argv);
	return err;
}
#endif

static int
mountit(const char *arg)
{
	int	err;
	char	*s;
	char	*buf;
	char	*cp;
	char	*fstype, *source, *opts, *target;

	err = 0;

	/*
	 * Copy everything to a buffer we can modify.
	 */
	s = buf = malloc(strlen(arg) + 1);
	if (!buf) {
		perror(arg);
		return -1;
	}
	(void )strcpy(s, arg);

	/*
	 * Eat leading white.
	 */
	while (*s && *s == ' ' && *s == '\t')
		s++;
	/*
	 * Get fstype.
	 */
	fstype = cp = s;
	while (*cp && *cp != ':' && *cp != ' ' && *cp != '\t')
		cp++;
	if (fstype == cp || *cp != ':') {
		(void )fprintf(stderr, "%s: Missing FS type\n", arg);
		err = -1;
		goto out;
	}
	*cp++ = '\0';

	s = cp;
	/*
	 * Eat leading white.
	 */
	while (*s && *s == ' ' && *s == '\t')
		s++;
	/*
	 * Get source.
	 */
	source = cp = s;
	while (*cp && *cp != ' ' && *cp != '\t')
		cp++;
	if (source == cp) {
		(void )fprintf(stderr, "%s: Missing source\n", arg);
		err = -1;
		goto out;
	}
	if (*cp)
		*cp++ = '\0';

	s = cp;
	/*
	 * Eat leading white.
	 */
	while (*s && ((*s == ' ') || (*s == '\t')))
		s++;
	/*
	 * Get opts.
	 */
	opts = cp = s;
	while (*cp && *cp != ' ' && *cp != '\t')
		cp++;
	if (opts == cp) {
		(void )fprintf(stderr, "%s: Missing opts\n", arg);
		err = -1;
		goto out;
	}
	if (*cp)
		*cp++ = '\0';

	s = cp;
	/*
	 * Eat leading white.
	 */
	while (*s && ((*s == ' ') || (*s == '\t')))
		s++;
	/*
	 * Get target
	 */
	target = cp = s;
	while (*cp && *cp != ' ' && *cp != '\t')
		cp++;
	if (target == cp) {
		target = opts;
		opts = NULL;
	}
	if (*cp)
		*cp++ = '\0';

	err = mkdir(target, 0777);
	if (err && errno != EEXIST)
		perror(target);
	err = mount(source, target, fstype, 0, opts);
	if (err)
		perror(arg);

out:
	free(buf);

	return err;
}

static void
usage()
{

	(void )fprintf(stderr,
		       "Usage: test_mounts [-a] [-m <driver>] [-r <mntpath>]"
		       " [<mntspec> ...]\n"
		       "\n"
		       "Where <mntspec> is:\n"
		       "<fstype>:<source>[\\t ]+"
		       "[[opt][,opt]...][\\t ]+<target>");
	exit(1);
}
