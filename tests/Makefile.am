noinst_PROGRAMS = test_ipath test_copy test_stats test_path test_mounts

CLEANFILES=drv_data.c

if WITH_NATIVE_DRIVER
NATIVE_DRIVER_NAME=native
NATIVE_DRIVER_DIR= $(top_srcdir)/drivers/native
NATIVE_DRIVER_CFLAGS= -I$(NATIVE_DRIVER_DIR)
NATIVE_DRIVER_LIB= $(NATIVE_DRIVER_DIR)/libsysio_native.a
else
NATIVE_DRIVER_NAME=native
NATIVE_DRIVER_CFLAGS=
NATIVE_DRIVER_LIB=
endif

DRIVERS=$(NATIVE_DRIVER_NAME)

CMNSRC=drv_init_all.c drv_data.c
CFL=$(AM_CFLAGS) $(AM_CPPFLAGS) \
	$(NATIVE_DRIVER_CFLAGS)
LIBS=$(NATIVE_DRIVER_LIB) $(top_srcdir)/src/libsysio.a

test_ipath_SOURCES=test_ipath.c $(CMNSRC)
test_ipath_CFLAGS=$(CFL)
test_ipath_LDADD=$(LIBS)
test_ipath_DEPENDENCIES=$(LIBS)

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

drv_data.c: $(CONFIG_DEPENDENCIES) gendrvdata.sh
	test -z "drv_data.c" && rm -f drv_data.c; \
	$(SHELL) gendrvdata.sh $(DRIVERS) > drv_data.c

include $(top_srcdir)/Rules.make
