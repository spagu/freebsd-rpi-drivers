# Shared by the VCHIQ modules (vchiq, bcm2835_audio).
#
# The sources come from the FreeBSD tree in SYSDIR.  tools/prepare-src.sh
# copies them to driver/src and applies patches/*.patch there; SYSDIR is
# not changed.  The flags are those of the vchiq lines of
# sys/conf/files.arm64 in FreeBSD 15.1.

.include "${.PARSEDIR}/common.mk"

VCHIQ_TOP=	${.CURDIR:H:H}
VCHIQ_SRC=	${.CURDIR:H}/src/sys

# A failed preparation stops the build, so that an old copy in driver/src
# is never compiled; clean and deinstall need no sources.
.if !make(clean) && !make(cleandir) && !make(deinstall)
_VCHIQ_PREP!=	sh ${VCHIQ_TOP}/tools/prepare-src.sh ${SYSDIR} \
		    ${VCHIQ_TOP}/patches ${.CURDIR:H}/src >&2 && echo ok || echo failed
.if ${_VCHIQ_PREP} != "ok"
.error tools/prepare-src.sh failed for SYSDIR=${SYSDIR}
.endif
.endif

VCHIQ_CFLAGS=	-DUSE_VCHIQ_ARM -D__VCCOREVER__=0x04000000 \
		-I${VCHIQ_SRC}/contrib/vchiq
