lib_LIBRARIES = libsysio.a

libsysio_a_SOURCES = chdir.c chmod.c chown.c dev.c dup.c fcntl.c file.c fs.c \
	fsync.c getdirentries.c init.c inode.c ioctl.c ioctx.c iowait.c \
	link.c lseek.c mkdir.c mknod.c mount.c namei.c open.c read.c rename.c \
	rmdir.c stat.c stat64.c statvfs.c statvfs64.c symlink.c truncate.c \
	unlink.c \
	utime.c write.c access.c

include $(top_srcdir)/Rules.make

if WITH_CPLANT_YOD
YOD_DRIVER_FLAGS = -DCPLANT_YOD
else
YOD_DRIVER_FLAGS =
endif
AM_CPPFLAGS += ${YOD_DRIVER_FLAGS}
