#include <stdio.h>
#include <stdlib.h>
#include <aio.h>

#define	NREGIONS	10

#define RSIZE		262144

int
main()
{
	char	*file;
	int	fd;
	off_t	off;
	struct aiocb control[NREGIONS];
	int	i;
	struct aiocb *list[NREGIONS];
	int	err;
	int	cc;

	file = "/tmp/data";
	fd = open(file, O_RDONLY);
	if (fd < 0) {
		perror(file);
		exit(1);
	}

	(void )memset(control, 0, sizeof(control));

	off = 1;
	for (i = NREGIONS - 1; i >= 0; i--) {
		control[i].aio_fildes = fd;
		control[i].aio_lio_opcode = LIO_READ;
		control[i].aio_buf = malloc(RSIZE);
		if (!control[i].aio_buf) {
			perror("malloc");
			exit(1);
		}
		control[i].aio_nbytes = RSIZE;
		control[i].aio_offset = off;
		list[i] = &control[i];
		off += RSIZE;
	}

	if (lio_listio(LIO_WAIT,
	    (struct aiocb *const *)list,
	    NREGIONS,
	    NULL) != 0) {
		perror(file);
		exit(1);
	}

	for (i = 0; i < NREGIONS; i++) {
		off = control[i].aio_offset;
		err = aio_error(&control[i]);
		cc = aio_return(&control[i]);
		(void )printf("%d:%ld: cc %ld (buf %p)", i, off, cc, control[i].aio_buf);
		if (cc < 0)
			(void )printf(" (%s)", strerror(err));
		putchar('\n');
	}

	if (close(fd) != 0) {
		perror(file);
		exit(1);
	}

	exit(0);
}
