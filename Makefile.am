AUTOMAKE_OPTIONS=1.6

if WITH_TESTS
TESTDIR = tests
else
TESTDIR =
endif

include $(top_srcdir)/src/module.mk 
include $(top_srcdir)/include/module.mk
include $(top_srcdir)/tests/module.mk
include $(top_srcdir)/dev/stdfd/module.mk 
include $(top_srcdir)/drivers/incore/module.mk 
include $(top_srcdir)/drivers/native/module.mk 
include $(top_srcdir)/drivers/yod/module.mk

lib_LIBRARIES = ${LIBBUILD_DIR}/libsysio.a

__LIBBUILD_DIR__libsysio_a_SOURCES = $(SRCDIR_SRCS) $(STDFD_SRCS) \
	$(INCORE_SRCS) $(NATIVE_SRCS) $(YOD_SRCS)

include $(top_srcdir)/Rules.make

EXTRA_DIST = Rules.make $(TESTS_EXTRA) $(SRCDIR_EXTRA) \
	$(INCLUDE_EXTRA) $(STDFD_EXTRA) $(INCORE_EXTRA) \
	$(NATIVE_EXTRA) $(YOD_EXTRA)

AM_CPPFLAGS += ${YOD_DRIVER_FLAGS}

really-clean: testsclean maintainer-clean
	-rm -rf autom4te-2.53.cache
	-rm -rf .deps
	-rm -f Makefile.in 
	-rm -f compile depcomp INSTALL install-sh missing mkinstalldirs \
		configure aclocal.m4 
	-rm -f config.guess config.sub
	-rm -rf $(LIBBUILD_DIR)
	-rm -f libsysio*.tar.gz
	cd $(TESTDIR); rm -rf Makefile Makefile.in .deps

tests: $(lib_LIBRARIES) FORCE
	cd $(TESTDIR); make
testsclean: FORCE
	cd $(TESTDIR); make clean
clean: testsclean clean-am
FORCE:
