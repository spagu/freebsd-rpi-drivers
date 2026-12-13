# Top-level targets.  `test` and `coverage` run anywhere with a C
# compiler; `module`, `load`, `unload` and `status` need FreeBSD.

help:
	@echo "make test      host tests for the kernel-independent code"
	@echo "make coverage  host tests; fails below 100% line or branch coverage"
	@echo "make module    build driver/rp1fan.ko (FreeBSD)"
	@echo "make load      load the module and show its log (FreeBSD, root)"
	@echo "make unload    unload the module; the fan stays at full speed (FreeBSD, root)"
	@echo "make install   build, copy the module to /boot/modules, run kldxref (FreeBSD, root)"
	@echo "make deinstall remove the module file, refresh kldxref (FreeBSD, root)"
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

# DESTDIR and MODDIR are overridable, e.g. for an image under construction.
DESTDIR?=
MODDIR?=/boot/modules

# Persisting sysctls: uncomment lines in /etc/sysctl.conf, for example
#   hw.rp1fan.trip0=45000     # level 1 from 45 C
#   hw.rp1fan.hyst=3000       # leave a level 3 C below its threshold
# The module must be loaded first (kld_list in /etc/rc.conf).
install: module
	mkdir -p $(DESTDIR)$(MODDIR)
	install -m 555 driver/rp1fan.ko $(DESTDIR)$(MODDIR)/rp1fan.ko
	kldxref $(DESTDIR)$(MODDIR)
	@echo "installed $(DESTDIR)$(MODDIR)/rp1fan.ko"
	@echo "to load at every boot:  sysrc kld_list+=rp1fan"

deinstall:
	rm -f $(DESTDIR)$(MODDIR)/rp1fan.ko
	kldxref $(DESTDIR)$(MODDIR)
	@echo "removed; remove rp1fan from kld_list:  sysrc kld_list-=rp1fan"
	@echo "a loaded module stays until kldunload (the fan is then left at full speed)"

status:
	sysctl hw.rp1fan

clean:
	(cd tests && $(MAKE) clean)
	-(cd driver && $(MAKE) clean)

.PHONY: help test coverage module load unload install deinstall status clean
