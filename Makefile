#############################################################################
#
#     This Cplant(TM) source code is the property of Sandia National
#     Laboratories.
#
#     This Cplant(TM) source code is copyrighted by Sandia National
#     Laboratories.
#
#     The redistribution of this Cplant(TM) source code is subject to the
#     terms of the GNU Lesser General Public License
#     (see cit/LGPL or http://www.gnu.org/licenses/lgpl.html)
#
#     Cplant(TM) Copyright 1998-2003 Sandia Corporation. 
#     Under the terms of Contract DE-AC04-94AL85000, there is a non-exclusive
#     license for use of this work by or on behalf of the US Government.
#     Export of this program may require a license from the United States
#     Government.
#
#############################################################################

# This library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
# 
# This library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
# Lesser General Public License for more details.
# 
# You should have received a copy of the GNU Lesser General Public
# License along with this library; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
#
# Questions or comments about this library should be sent to:
#
# Lee Ward
# Sandia National Laboratories, New Mexico
# P.O. Box 5800
# Albuquerque, NM 87185-1110
#
# lee@sandia.gov

CFLAGS=	-ansi -W -Wall -g -D_FILE_OFFSET_BITS=64

RANLIB=	ranlib

OBJ=	init.o fs.o mount.o inode.o namei.o ioctx.o file.o open.o dup.o chdir.o read.o write.o fsync.o iowait.o statvfs.o lseek.o ioctl.o mkdir.o symlink.o fcntl.o truncate.o rmdir.o unlink.o chown.o chmod.o stat.o fs_native.o

all:	libsysio.a

libsysio.a: $(OBJ)
	${AR} cr libsysio.a $(OBJ)
	${RANLIB} libsysio.a

test_ipath: test_ipath.o libsysio.a
#	${CC} $(CFLAGS) -o test_ipath test_ipath.o libsysio.a -lefence
	${CC} $(CFLAGS) -o test_ipath test_ipath.o libsysio.a

test_copy: test_copy.o libsysio.a
	${CC} $(CFLAGS) -o test_copy test_copy.o libsysio.a

clean:
	${RM} libsysio.a $(OBJ) test_ipath test_ipath.o test_copy test_copy.o
