lib_LIBRARIES = libsysio_stdfd.a

EXTRA_DIST = stdfd.h

libsysio_stdfd_a_SOURCES = stdfd.c

include $(top_srcdir)/Rules.make

if WITH_CPLANT_YOD
YOD_DRIVER_FLAGS = -DCPLANT_YOD $(YOD_DRIVER_INCLUDE)
else
YOD_DRIVER_FLAGS = 
endif

AM_CPPFLAGS += $(YOD_DRIVER_FLAGS)
