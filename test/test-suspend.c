#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <aio.h>

int
main()
{
	const char *path = "/dev/zero";
	struct aiocb control;
	const struct aiocb *list;
	static char buf[64 * 1024];
	ssize_t	cc;

	(void )memset(&control, 0, sizeof(control));
	control.aio_fildes = open(path, O_RDONLY);
	if (control.aio_fildes < 0) {
		perror(path);
		exit(1);
	}
	control.aio_lio_opcode = LIO_WRITE;
	control.aio_buf = buf;
	control.aio_nbytes = sizeof(buf);
	(void )memset(&control.aio_sigevent, 0, sizeof(struct sigevent));

	if (aio_read(&control) != 0) {
		perror(path);
		exit(1);
	}
	list = &control;
	if (aio_suspend(&list, 1, NULL) != 0) {
		perror(path);
		exit(1);
	}
	if (aio_error(&control) != 0) {
		perror(path);
		exit(1);
	}
	cc = aio_return(&control);
	if (cc < 0) {
		perror(path);
		exit(1);
	}
	if (close(control.aio_fildes) != 0) {
		perror(path);
		exit(1);
	}

	return 0;
}
