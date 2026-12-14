# Kernel module build (BSD make, on FreeBSD with kernel sources in
# /usr/src or SYSDIR pointing at them).

COMMON=	${.CURDIR}/../../../common
.PATH:	${COMMON}

KMOD=	rp1fan
SRCS=	rp1fan.c rp1fan_hw.c rp1fan_logic.c rp1fan_map.c rp1fan_sysctl.c
SRCS+=	rpi_board.c rpi_detect.c
SRCS+=	bus_if.h device_if.h ofw_bus_if.h

CFLAGS+= -I${COMMON}

.include "${.CURDIR}/../../../common/version.mk"
.include <bsd.kmod.mk>
