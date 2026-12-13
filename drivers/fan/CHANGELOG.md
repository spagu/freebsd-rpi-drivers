# Changelog

## 0.1.0 (unreleased)

Tested on a Raspberry Pi 5 Model B under FreeBSD 15.0-RELEASE arm64 on 2026-11-29: build, load, fan speeds, range checks, unload, start at boot. Results are in the README, section Tests. 

FreeBSD 15.1-RELEASE-p7, same board, partly tested: the module builds against the 15.1 kernel headers with 0 warnings and needed no source change (the version stays 0.1.0). Loaded from `kld_list` it attached in 2 of 2 boots, reads the temperature, sets level 1 at speed 75 once warm, and `sysctl hw.rp1fan` answers. Not run on 15.1: manual speeds, range checks, `kldunload` and reload, because the board was in use for other tests. Whether the 15.0 results for those steps still hold on 15.1 is unmeasured.

### Fixed

- README, Build and install: the commands run as root (`su -`) instead of through `sudo`, which the FreeBSD Raspberry Pi image does not have.

### Added

- `make install` and `make deinstall`: copy `rp1fan.ko` to `/boot/modules` (`DESTDIR`, `MODDIR` overridable) and refresh `kldxref`; README shows sysctl lines for `/etc/sysctl.conf`.
- `rp1fan`, a kernel module for the Raspberry Pi 5 fan: SoC temperature once a second, four levels with hysteresis, fan stopped below the first threshold, full speed without a valid sensor reading and after unload, a check of the board and of the RP1 chip before any register is written, `hw.rp1fan` sysctl tree with range checks.
- Host tests for the logic and the register sequences, 100% line and branch coverage; `make coverage` fails below that.
- `docs/fan-connector.svg`: where the fan plugs in.
- `patches/upstream/`: three patches for the fan modules of `aphor/FreeBSD15-RPi5-modules` (sysctl range checks, invalid sensor reading, threshold mapping); not compiled.
- `Makefile`, `LICENSE` (BSD-2-Clause), `README.md`, `.gitignore`.
