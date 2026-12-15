# The version of every kernel module: VERSION at the top of the repository.
# A module Makefile includes this file before bsd.kmod.mk, by its path to
# common/, for example
#	.include "${.CURDIR}/../../../../common/version.mk"
# It adds rpi_version.c (the version string in the module) and the macro
# RPI_VERSION that rpi_version.c and the wifi module use.  It also includes
# srctree.mk, which stops a build from a source tree of another release.

RPI_VERSION!=	cat ${.PARSEDIR}/../VERSION
.PATH:		${.PARSEDIR}
SRCS+=		rpi_version.c
CFLAGS+=	-DRPI_VERSION=\"${RPI_VERSION}\"

.include "${.PARSEDIR}/srctree.mk"
