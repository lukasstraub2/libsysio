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
getwd(char *buf, size_t size)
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
        if (len >= size) {
                errno = ERANGE;
                return NULL;
        }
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
