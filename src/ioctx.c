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

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/queue.h>

#include "sysio.h"
#include "inode.h"

/*
 * Asynchronous IO context support.
 */

/*
 * List of all outstanding (in-flight) asynch IO requests tracked
 * by the system.
 */
LIST_HEAD( ,ioctx) aioq;

/*
 * Initialization. Must be called before using any other routine in this
 * module.
 */
int
_sysio_ioctx_init()
{

	LIST_INIT(&aioq);
	return 0;
}

/*
 * Allocate and initialisze a new IO context.
 */
struct ioctx *
_sysio_ioctx_new(struct inode *ino,
		 const struct iovec *iov,
		 size_t iovlen,
		 _SYSIO_OFF_T offset)
{
	struct ioctx *ioctx;

	ioctx =
	    malloc(sizeof(struct ioctx) + iovlen * sizeof(struct iovec));
	if (!ioctx)
		return NULL;

	I_REF(ino);

	ioctx->ioctx_iovec = (void *)ioctx + sizeof(struct ioctx);
	(void )memcpy((void *)ioctx->ioctx_iovec,
		      iov,
		      iovlen * sizeof(struct iovec));
	IOCTX_INIT(ioctx,
		   0,
		   (ioid_t )ioctx,
		   ino,
		   ioctx->ioctx_iovec,
		   iovlen,
		   offset);

	/*
	 * Link request onto the outstanding requests queue.
	 */
	LIST_INSERT_HEAD(&aioq, ioctx, ioctx_link);

	return ioctx;
}

/*
 * Add an IO completion call-back to the end of the context call-back queue.
 * These are called in iowait() as the last thing, right before the context
 * is destroyed.
 *
 * They are called in order. Beware.
 */
int
_sysio_ioctx_cb(struct ioctx *ioctx,
		void (*f)(struct ioctx *, void *),
		void *data)
{
	struct ioctx_callback *entry;

	entry = malloc(sizeof(struct ioctx_callback));
	if (!entry)
		return -ENOMEM;

	entry->iocb_f = f;
	entry->iocb_data = data;

	TAILQ_INSERT_TAIL(&ioctx->ioctx_cbq, entry, iocb_next);

	return 0;
}

/*
 * Find an IO context given it's identifier.
 *
 * NB: This is dog-slow. If there are alot of these, we will need to change
 * this implementation.
 */
struct ioctx *
_sysio_ioctx_find(ioid_t id)
{
	struct ioctx *ioctx;

	for (ioctx = aioq.lh_first; ioctx; ioctx = ioctx->ioctx_link.le_next)
		if (ioctx->ioctx_id == id)
			return ioctx;

	return NULL;
}

/*
 * Wait for asynchronous IO operation to complete, return status
 * and dispose of the context.
 *
 * Note:
 * The context is no longer valid after return.
 */
ssize_t
_sysio_ioctx_wait(struct ioctx *ioctx)
{
	int	err;
	ssize_t	cc;

	/*
	 * Wait for async operation to complete.
	 */
	while (!(*ioctx->ioctx_ino->i_ops.inop_iodone)(ioctx))
		;

	/*
	 * Get status.
	 */
	err = 0;
	cc = ioctx->ioctx_cc;
	if (cc < 0)
		cc = -ioctx->ioctx_errno;

	/*
	 * Dispose.
	 */
	_sysio_ioctx_complete(ioctx);

	return cc;
}

/*
 * Complete an asynchronous IO request.
 */
void
_sysio_ioctx_complete(struct ioctx *ioctx)
{
#if 0
	struct inode *ino;
#endif
	struct ioctx_callback *entry;

	/*
	 * Unlink from the file record's outstanding request queue.
	 */
	LIST_REMOVE(ioctx, ioctx_link);

#if 0
	/*
	 * Wait for IO to complete and remember completion values.
	 */
	ino = ioctx->ioctx_ino;
	while (ino && !(*ino->i_ops.inop_iodone)(ioctx))
		;
#endif

	/*
	 * Run the call-back queue.
	 */
	while ((entry = ioctx->ioctx_cbq.tqh_first)) {
		TAILQ_REMOVE(&ioctx->ioctx_cbq, entry, iocb_next);
		(*entry->iocb_f)(ioctx, entry->iocb_data);
		free(entry);
	}

	if (ioctx->ioctx_fast)
		return;

	I_RELE(ioctx->ioctx_ino);
	free(ioctx);
}
