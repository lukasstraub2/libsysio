
if WITH_TESTS
TESTS = tests
else
TESTS =
endif

if WITH_CPLANT_TESTS
SUBDIRS = $(TESTS)
else
if WITH_CPLANT_YOD
SUBDIRS = src drivers dev
else
SUBDIRS = src drivers dev $(TESTS)
endif
endif

EXTRA_DIST = Rules.make \
	include/dev.h include/file.h include/fs.h include/inode.h \
	include/mount.h include/sysio.h include/sysio-symbols.h

really-clean: maintainer-clean
	-rm -rf autom4te-2.53.cache
	-rm -rf .deps
	-rm -f Makefile.in \
		drivers/native/Makefile.in drivers/incore/Makefile.in \
		drivers/yod/Makefile.in \
		drivers/Makefile.in \
		dev/stdfd/Makefile.in \
		dev/Makefile.in \
		src/Makefile.in tests/Makefile.in
	-rm -f compile depcomp INSTALL install-sh missing mkinstalldirs \
		configure aclocal.m4
	-rm -f config.guess config.sub
