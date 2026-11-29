# Top-level targets.  `test` and `coverage` run anywhere with a C
# compiler; `module`, `load`, `unload` and `status` need FreeBSD.

help:
	@echo "make test      host tests for the kernel-independent code"
	@echo "make coverage  host tests; fails below 100% line or branch coverage"
	@echo "make module    build driver/rp1fan.ko (FreeBSD)"
	@echo "make load      load the module and show its log (FreeBSD, root)"
	@echo "make unload    unload the module; the fan stays at full speed (FreeBSD, root)"
	@echo "make status    show hw.rp1fan sysctl values (FreeBSD)"
	@echo "make clean     remove build output"

test:
	cd tests && $(MAKE) test

coverage:
	cd tests && $(MAKE) coverage

module:
	cd driver && $(MAKE)

load: module
	kldload ./driver/rp1fan.ko
	dmesg | grep rp1fan: | tail -5

unload:
	kldunload rp1fan

status:
	sysctl hw.rp1fan

clean:
	cd tests && $(MAKE) clean
	-cd driver && $(MAKE) clean

.PHONY: help test coverage module load unload status clean
