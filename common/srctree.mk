# Stop a build when the kernel source tree is another FreeBSD release than
# the running kernel: a module built from the wrong tree does not load.
# The same check as checkTree() in tools/drivers.sh, for a build started in
# a driver directory.  common/version.mk includes this file, so every module
# Makefile has it.  SYSDIR defaults to /usr/src/sys.  Release means major and
# minor of __FreeBSD_version (1501000 is 1501), so a patch level does not
# matter.  Skipped for clean targets and where `uname -K` does not exist.

.if !make(clean) && !make(cleandir)
_rpiSysdir=	${SYSDIR:U/usr/src/sys}
_rpiKernelRel!=	uname -K 2>/dev/null | awk 'NF { print int($$1 / 1000) }' || true
.if !empty(_rpiKernelRel)
_rpiTreeRel!=	awk '$$1 == "\#define" && $$2 == "__FreeBSD_version" { print int($$3 / 1000); exit }' \
		${_rpiSysdir}/sys/param.h 2>/dev/null || true
.if empty(_rpiTreeRel)
.error no ${_rpiSysdir}/sys/param.h; set SYSDIR=<path to the sys/ tree of the running kernel>
.elif ${_rpiTreeRel} != ${_rpiKernelRel}
.error ${_rpiSysdir} is FreeBSD release ${_rpiTreeRel}, the kernel is ${_rpiKernelRel}; set SYSDIR=<path to a matching sys/ tree>
.endif
.endif
.endif
