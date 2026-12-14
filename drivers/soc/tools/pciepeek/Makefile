# Test-only kernel module (BSD make, FreeBSD with kernel sources): a
# read-only view of the Pi 5's PCIe host controller registers that the
# firmware itself reads.  Not part of `make modules` or `make install`.

.PATH: ${.CURDIR}/.. ${.CURDIR}/../../driver/common ${.CURDIR}/../../../../common

KMOD=	pciepeek
SRCS=	pciepeek.c pciedump_regs.c rpisoc_board.c rpisoc_detect.c rpi_board.c rpi_detect.c
SRCS+=	device_if.h bus_if.h ofw_bus_if.h opt_platform.h

CFLAGS+= -I${.CURDIR}/.. -I${.CURDIR}/../../driver/common -I${.CURDIR}/../../../../common

.include "${.CURDIR}/../../../../common/version.mk"
.include <bsd.kmod.mk>
