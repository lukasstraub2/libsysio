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
 * #############################################################################
 * #
 * #     This Cplant(TM) source code is the property of Sandia National
 * #     Laboratories.
 * #
 * #     This Cplant(TM) source code is copyrighted by Sandia National
 * #     Laboratories.
 * #
 * #     The redistribution of this Cplant(TM) source code is subject to the
 * #     terms of the GNU Lesser General Public License
 * #     (see cit/LGPL or http://www.gnu.org/licenses/lgpl.html)
 * #
 * #     Cplant(TM) Copyright 1998-2003 Sandia Corporation. 
 * #     Under the terms of Contract DE-AC04-94AL85000, there is a non-exclusive
 * #     license for use of this work by or on behalf of the US Government.
 * #     Export of this program may require a license from the United States
 * #     Government.
 * #
 * #############################################################################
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

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/queue.h>

#include "sysio.h"
#include "inode.h"
#include "mount.h"
#include "file.h"

struct pnode *_sysio_cwd = NULL;

int
chdir(const char *path)
{
        int     err;
        struct pnode *pno;

        err = _sysio_namei(_sysio_cwd, path, 0, NULL, &pno);
        if (err) {
                errno = -err;
                return -1;
        }

        if (_sysio_cwd)
                P_RELE(_sysio_cwd);

        _sysio_cwd = pno;
        return 0;
}

char    *
getwd(char *buf)
{
        size_t  len, n;
        struct pnode *tmp;
        char    *cp;

        /*
         * First pass: Traverse to the root of the sub-tree, remembering
         * lengths.
         */
        len = 0;
        tmp = _sysio_cwd;
        do {
                n = tmp->p_base->pb_name.len;
                len += tmp->p_base->pb_name.len;
                if (n)
                        len++;
                tmp = tmp->p_parent;
                /*
                 * Traverse mount points.
                 */
                while (tmp->p_mount->mnt_root == tmp &&
                       tmp != tmp->p_mount->mnt_covers)
                        tmp = tmp->p_mount->mnt_root;
        } while (tmp != tmp->p_parent);
        if (!len)
                len++;
        /*
         * Fill in the path buffer -- Backwards, since we're starting
         * from the end.
         */
        cp = buf;
        *cp = PATH_SEPARATOR;
        cp += len;
        *cp = '\0';                                     /* NUL term */
        tmp = _sysio_cwd;
        do {
                cp -= tmp->p_base->pb_name.len;
                n = tmp->p_base->pb_name.len;
                if (n) {
                        (void )strncpy(cp, tmp->p_base->pb_name.name, n);
                        *--cp = PATH_SEPARATOR;
                }
                tmp = tmp->p_parent;
                /*
                 * Traverse mount points.
                 */
                while (tmp->p_mount->mnt_root == tmp &&
                       tmp != tmp->p_mount->mnt_covers)
                        tmp = tmp->p_mount->mnt_root;
        } while (tmp != tmp->p_parent);

        return buf;
}

/*
 * Return path tracked by the path ancestor chain.
 *
 * If the buf pointer is NULL, a buffer large enough to hold the path
 * is allocated from the heap.
 */
static int
_sysio_p_path(struct pnode *pno, char **buf, size_t size)
{
	struct pnode *cur;
	size_t	len;
	size_t	n;
	char	*cp;

	cur = pno;

	/*
	 * Walk up the tree to the root, summing the component name
	 * lengths and counting the vertices.
	 */
	len = 0;
	n = 0;
	do {
		/*
		 * Traverse back through mounts.
		 */
		while (pno->p_mount->mnt_root == pno &&
		       pno != pno->p_mount->mnt_covers)
			pno = pno->p_mount->mnt_root;
		/*
		 * Add length of this component to running sum and
		 * account for this vertex.
		 */
		assert((len >= pno->p_base->pb_name.len &&
			(size_t )~0 - pno->p_base->pb_name.len > len) ||
		       (size_t )~0 - len > pno->p_base->pb_name.len);
		len += pno->p_base->pb_name.len;
		n++;
		assert(n);
		pno = pno->p_parent;
	} while (pno != pno->p_parent);

	if (!*buf)
		size = len + n + 1;
	if (len >= size || n >= size - len)
		return -ERANGE;
	if (!*buf) {
		/*
		 * Allocate path buffer from the heap.
		 */
		*buf = malloc(size * sizeof(char));
		if (!*buf)
			return -ENOMEM;
	}

	/*
	 * Fill in the path buffer.
	 */
	pno = cur;
	cp = *buf + len + n;
	*cp = '\0';					/* NUL terminate */
	do {
		/*
		 * Traverse back through mounts.
		 */
		while (pno->p_mount->mnt_root == pno &&
		       pno != pno->p_mount->mnt_covers)
			pno = pno->p_mount->mnt_root;
		/*
		 * Add component and separator.
		 */
		cp -= pno->p_base->pb_name.len;
		(void )memcpy(cp, pno->p_base->pb_name.name,
			      pno->p_base->pb_name.len);

		*--cp = PATH_SEPARATOR;
		pno = pno->p_parent;
	} while (pno != pno->p_parent);

	return 0;
}

char *
getcwd(char *buf, size_t size)
{
	int	err;

	err = _sysio_p_path(_sysio_cwd, &buf, buf ? size : 0);
	if (err) {
		errno = -err;
		return NULL;
	}
	return buf;
}

#if defined(__GLIBC__) && defined(ALPHA_LINUX)
char *
__getcwd(char *buf, size_t size)
{
	return getcwd(buf, size);
}
#endif

