noinst_PROGRAMS = test_copy test_stats test_path test_mounts test_list \
	test_getcwd test_stdfd test_link test_unlink test_rename test_driver

CLEANFILES=drv_data.c

if WITH_NATIVE_DRIVER
NATIVE_DRIVER_NAME=native
NATIVE_DRIVER_CFLAGS= -I$(top_srcdir)/drivers/native
NATIVE_DRIVER_LIB= $(top_builddir)/drivers/native/libsysio_native.a
else
NATIVE_DRIVER_NAME=native
NATIVE_DRIVER_CFLAGS=
NATIVE_DRIVER_LIB=
endif

if WITH_INCORE_DRIVER
INCORE_DRIVER_NAME=incore
INCORE_DRIVER_CFLAGS= -I$(top_srcdir)/drivers/incore
INCORE_DRIVER_LIB= $(top_builddir)/drivers/incore/libsysio_incore.a
else
INCORE_DRIVER_NAME=incore
INCORE_DRIVER_CFLAGS=
INCORE_DRIVER_LIB=
endif

if WITH_STDFD_DEV
STDFD_DEV_NAME=stdfd
STDFD_DEV_CFLAGS= -I$(top_srcdir)/dev/stdfd
STDFD_DEV_LIB= $(top_builddir)/dev/stdfd/libsysio_stdfd.a
else
STDFD_DEV_NAME=stdfd
STDFD_DEV_CFLAGS=
STDFD_DEV_LIB=
endif

if WITH_CPLANT_YOD
YOD_DRIVER_NAME=yod
YOD_DRIVER_CFLAGS= -DCPLANT_YOD
YOD_DRIVER_LIB=$(top_builddir)/drivers/yod/libsysio_yod.a
else
YOD_DRIVER_NAME=
YOD_DRIVER_CFLAGS=
endif

DRIVERS=$(NATIVE_DRIVER_NAME) $(INCORE_DRIVER_NAME) $(YOD_DRIVER_NAME) $(STFD_DEV_NAME)

CMNSRC=drv_init_all.c drv_data.c

BUILT_SOURCES=drv_data.c
check_PROGRAMS=test_driver
if TEST_ALPHA_ARG
TESTS_ENVIRONMENT=IS_ALPHA=yes
else
TESTS_ENVIRONMENT=IS_ALPHA=no
endif
TESTS=test_all.pl

CFL=$(AM_CFLAGS) $(AM_CPPFLAGS) \
	$(NATIVE_DRIVER_CFLAGS) $(INCORE_DRIVER_CFLAGS) \
	$(STDFD_DEV_CFLAGS) $(YOD_DRIVER_CFLAGS)

LIBS=$(NATIVE_DRIVER_LIB) $(INCORE_DRIVER_LIB) \
	$(STDFD_DEV_LIB) $(YOD_DRIVER_LIB) \
	$(top_builddir)/src/libsysio.a

test_copy_SOURCES=test_copy.c $(CMNSRC)
test_copy_CFLAGS=$(CFL)
test_copy_LDADD=$(LIBS)
test_copy_DEPENDENCIES=$(LIBS)

test_stats_SOURCES=test_stats.c $(CMNSRC)
test_stats_CFLAGS=$(CFL)
test_stats_LDADD=$(LIBS)
test_stats_DEPENDENCIES=$(LIBS)

test_path_SOURCES=test_path.c $(CMNSRC)
test_path_CFLAGS=$(CFL)
test_path_LDADD=$(LIBS)
test_path_DEPENDENCIES=$(LIBS)

test_mounts_SOURCES=test_mounts.c $(CMNSRC)
test_mounts_CFLAGS=$(CFL)
test_mounts_LDADD=$(LIBS)
test_mounts_DEPENDENCIES=$(LIBS)

test_list_SOURCES=test_list.c $(CMNSRC)
test_list_CFLAGS=$(CFL)
test_list_LDADD=$(LIBS)
test_list_DEPENDENCIES=$(LIBS)

test_getcwd_SOURCES=test_getcwd.c $(CMNSRC)
test_getcwd_CFLAGS=$(CFL)
test_getcwd_LDADD=$(LIBS)
test_getcwd_DEPENDENCIES=$(LIBS)

test_stdfd_SOURCES=test_stdfd.c $(CMNSRC)
test_stdfd_CFLAGS=$(CFL)
test_stdfd_LDADD=$(LIBS)
test_stdfd_DEPENDENCIES=$(LIBS)

test_link_SOURCES=test_link.c $(CMNSRC)
test_link_CFLAGS=$(CFL)
test_link_LDADD=$(LIBS)
test_link_DEPENDENCIES=$(LIBS)

test_unlink_SOURCES=test_unlink.c $(CMNSRC)
test_unlink_CFLAGS=$(CFL)
test_unlink_LDADD=$(LIBS)
test_unlink_DEPENDENCIES=$(LIBS)

test_rename_SOURCES=test_rename.c $(CMNSRC)
test_rename_CFLAGS=$(CFL)
test_rename_LDADD=$(LIBS)
test_rename_DEPENDENCIES=$(LIBS)

test_driver_SOURCES=test_driver.c sysio_tests.c sysio_stubs.c help.c $(CMNSRC)
test_driver_CFLAGS=$(CFL)
test_driver_LDADD=$(LIBS)
test_driver_DEPENDENCIES=$(LIBS)

EXTRA_DIST=$(shell ls *.pl *.pm) gendrvdata.sh test.h test_driver.h

drv_data.c: $(CONFIG_DEPENDENCIES) $(top_srcdir)/tests/gendrvdata.sh
	test -z "drv_data.c" && rm -f drv_data.c; \
	$(SHELL) $(top_srcdir)/tests/gendrvdata.sh $(DRIVERS) > drv_data.c

include $(top_srcdir)/Rules.make
