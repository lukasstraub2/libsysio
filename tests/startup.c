#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/queue.h>

#include "xtio.h"
#include "test.h"

#include "sysio.h"

int
_test_sysio_startup()
{
	int	err;
	const char *cwd;
	struct _sysio_boot_ctl control;

	err = _sysio_init();
	if (err)
		return err;
	err = drv_init_all();
	if (err)
		return err;
	control.buf = getenv("SYSIO_NAMESPACE");
	if (!(control.buf || (control.buf = getenv("SYSIO_MANUAL")))) {
		/*
		 * Assume a native mount at root.
		 */
		control.buf = "{mnt,dev=\"native:/\",dir=/,fl=0}";
	}
	cwd = getenv("SYSIO_CWD");
	if (!cwd)
		cwd = "/";
#if DEFER_INIT_CWD
	control.path = cwd;
#endif
#if SYSIO_TRACING
	control.tracing = getenv("SYSIO_TRACING") ? 1 : 0;
#endif
	err = _sysio_boot(&control);
	if (err)
		return err;

#if !DEFER_INIT_CWD
	err = chdir(cwd);
	if (err)
		return err;
#endif

	return 0;
}

void
_test_sysio_shutdown()
{

	_sysio_shutdown();
}
