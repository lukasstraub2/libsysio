
if WITH_TESTS
TESTS = tests
else
TESTS =
endif

SUBDIRS = src drivers $(TESTS)

really-clean: maintainer-clean
	-rm -rf autom4te-2.53.cache
	-rm -rf .deps
	-rm -f compile depcomp INSTALL install-sh missing mkinstalldirs \
		Makefile.in configure aclocal.m4
