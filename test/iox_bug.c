/******************************* x_simple.c **************************/

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/errno.h>
#include <sys/uio.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sysio.h>

#include "xtio.h"

/* #include <xtio.h> Not found in std include paths using mpicc */

/* Structure for strided I/O - should be defined in system include file
*/
#if 0
struct xtvec {
__off_t xtv_off; /* Stride/Extent offset. */
size_t xtv_len; /* Stride/Extent length. */
};
#endif

#define XTV_OFFSET 128
/*
# Larger than iovec elements. Thinking is
# multiple 32 byte iovec elements map to a single
# extent.
*/

int main (int ac, char **av)
{
int err;
ssize_t io_rtrn;
struct xtvec *xtv;
struct iovec *w_iovec;
struct iovec *r_iovec;
char *testpath = "/tmp/x_call_test";
char *writedata_1 = "0123456789012345678901234567890";
char readdata_1[32];
char *writedata_2 = "abcdefghijklmnopqrstuvwxyz!@#$%";
char readdata_2[32];
char *tmp_ptr;
int fd;

err = _test_sysio_startup();
        if (err) {
                errno = -err;
                perror("sysio startup");
                exit(1);
        }

fd = open(testpath, O_RDWR|O_CREAT|O_TRUNC, 0666);
if (fd < 0) {
fprintf(stderr, "Can't create %s : ", testpath);
perror("");
}
r_iovec = (struct iovec *)malloc(sizeof(struct iovec) * 2);
if (r_iovec == NULL) {
fprintf(stderr, "Cannot allocate memory for r_iovec : ");
perror("");
}
w_iovec = (struct iovec *)malloc(sizeof(struct iovec) * 2);
if (w_iovec == NULL) {
fprintf(stderr, "Cannot allocate memory for w_iovec : ");
perror("");
}
xtv = (struct xtvec *)malloc(sizeof(struct xtvec) * 2);
if (xtv == NULL) {
fprintf(stderr, "Cannot allocate memory for xtv : ");
perror("");
}

w_iovec[0].iov_base = writedata_1;
w_iovec[0].iov_len = strlen(writedata_1);
w_iovec[1].iov_base = writedata_2;
w_iovec[1].iov_len = strlen(writedata_2);

r_iovec[0].iov_base = readdata_1;
r_iovec[0].iov_len = sizeof(readdata_1) - 1;
r_iovec[1].iov_base = readdata_2;
r_iovec[1].iov_len = sizeof(readdata_2) - 1;

xtv[0].xtv_off = 0;
xtv[0].xtv_len = XTV_OFFSET;
xtv[1].xtv_off = XTV_OFFSET;
xtv[1].xtv_len = XTV_OFFSET;

if ((io_rtrn = writex(fd, w_iovec, 2, xtv, 1)) == -1 ) {
fprintf(stderr, "writex() error : ");
}
printf("writex() returned %ld\n", io_rtrn);

if (lseek(fd, 0, SEEK_SET) == -1) {
fprintf(stderr, "lseek() error : ");
perror("");
exit(1);
}

if ((io_rtrn = readx(fd, r_iovec, 2, xtv, 1)) == -1 ) {
fprintf(stderr, "readx() error : ");
perror("");
exit(1);
}
printf("readx() returned %ld\n", io_rtrn);

tmp_ptr = (char *)r_iovec[0].iov_base;
tmp_ptr[31] = '\0';
printf("r_iovec[0].iov_base = %s\n", (char *)r_iovec[0].iov_base);
tmp_ptr = (char *)r_iovec[1].iov_base;
tmp_ptr[31] = '\0';
printf("r_iovec[1].iov_base = %s\n", (char *)r_iovec[1].iov_base);

return(0);
}

/***************************** end of x_simple.c
************************/


