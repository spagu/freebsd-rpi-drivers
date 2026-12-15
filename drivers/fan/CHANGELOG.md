# Changelog

## Unreleased

### Tested

- 1.0.0 `rp1fan.ko` unloaded and loaded again on the Pi 5: fan at full speed after the unload, sensor read again after the load.

### Removed

- `patches/` with fixes for another project's fan modules. They are out of scope for this repository.

## 1.0.0 (2026-12-14)

The driver moved to the shared version of the repository (`VERSION` at the top, `1.0.0`, from the unreleased `0.1.0`). `rp1fan.ko` carries it as `rpi-drivers-version=1.0.0`.

Tested on a Raspberry Pi 5 Model B under FreeBSD 15.0-RELEASE (2026-11-29) and 15.1-RELEASE-p7 (2026-12-13): build, load, fan speeds, range checks, unload, start at boot; on 15.1 also hysteresis and settings from `/etc/sysctl.conf`. Both releases run the same source. Results are in the README, section Tests.

### Fixed

- README, Build and install: the commands run as root (`su -`) instead of through `sudo`, which the FreeBSD Raspberry Pi image does not have.

### Added

- `hw.rp1fan.hyst0` to `hyst3`: a hysteresis for each level. `hw.rp1fan.hyst` still works and sets all four; the defaults stay at 5000 ([#1](https://github.com/spagu/freebsd-rpi-fan/issues/1)).
- `make install` and `make deinstall`: copy `rp1fan.ko` to `/boot/modules` (`DESTDIR`, `MODDIR` overridable) and refresh `kldxref`; README shows sysctl lines for `/etc/sysctl.conf`.
- `rp1fan`, a kernel module for the Raspberry Pi 5 fan: SoC temperature once a second, four levels with hysteresis, fan stopped below the first threshold, full speed without a valid sensor reading and after unload, a check of the board and of the RP1 chip before any register is written, `hw.rp1fan` sysctl tree with range checks.
- Host tests for the logic and the register sequences, 100% line and branch coverage; `make coverage` fails below that.
- `docs/fan-connector.svg`: where the fan plugs in.
- `Makefile`, `LICENSE` (BSD-2-Clause), `README.md`, `.gitignore`.
