noinst_PROGRAMS = test_ipath test_copy

if WITH_NATIVE_DRIVER
NATIVE_DRIVER_DIR = $(top_srcdir)/drivers/native
NATIVE_DRIVER_CFLAGS = -I$(NATIVE_DRIVER_DIR)
NATIVE_DRIVER_LIB = $(NATIVE_DRIVER_DIR)/libsysio_native.a
else
NATIVE_DRIVER_CFLAGS =
NATIVE_DRIVER_LIB =
endif

CFL=$(AM_CFLAGS) $(AM_CPPFLAGS) \
	$(NATIVE_DRIVER_CFLAGS)
LIBS=$(NATIVE_DRIVER_LIB) $(top_srcdir)/src/libsysio.a

test_ipath_CFLAGS=$(CFL)
test_ipath_LDADD=$(LIBS)
test_ipath_DEPENDENCIES=$(LIBS)

test_copy_CFLAGS=$(CFL)
test_copy_LDADD=$(LIBS)
test_copy_DEPENDENCIES=$(LIBS)

include $(top_srcdir)/Rules.make
