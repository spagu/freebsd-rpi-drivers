# Changelog

Changes to the repository as a whole. Each driver has its own changelog in its directory.

## [Unreleased]

### Tested

- The 1.0.0 modules of every driver loaded on the Pi 2 B, Pi 3 B, Zero 2 W, Pi 4 and Pi 5 (results in each driver's changelog).

### Added

- Sponsor links: `.github/FUNDING.yml` and a Support section in the README.
- `tools/drivers.sh build|install` stops with a message naming `SYSDIR` when the kernel source tree is another FreeBSD release than the running kernel (`uname -K`). The README build section explains how to check and set `SYSDIR`.
- `common/srctree.mk`, included by `common/version.mk` and so by every module Makefile: a build started in a driver directory stops with a message naming `SYSDIR` when the kernel source tree is another release than the running kernel, as `tools/drivers.sh` does. BSD make only.
- `tools/drivers.sh -k`: go on after a failed driver, list every failure at the end, exit 1.

### Changed

- The firmware files of wifi and bluetooth are in one top-level folder, [firmware/](firmware/README.md) (`brcm/`, `cypress/`, `broadcom/`, one README, each licence once), instead of a `firmware/` folder in each of `drivers/wifi` and `drivers/bluetooth`. Only the place in the source tree changes, from the next release on: the 1.0.0 archive stays as published, the layout inside the wifi release archive is the same, and installed paths stay `/boot/firmware` (Wi-Fi) and `/usr/local/share/rpibt/firmware` (Bluetooth). Commands are unchanged: `make firmware`, each driver's `tools/fetch-firmware.sh` and `tools/prepare-card.*` find the files in the new place, and the board-named copies of `make firmware` in wifi now land in `firmware/`. The one `LICENCE.cypress` is the plain text the wifi copy had; the Bluetooth copy differed only by two Markdown heading marks.

- Patches that the build does not use left the repository: all of `patches/` in `drivers/soc` and `drivers/wifi`, and `hccontrol_le.diff` and `ng_btsocket_rfcomm_credits.patch` of `drivers/bluetooth/patches`. Only `drivers/audio/patches` (vchiq) and `drivers/bluetooth/patches/uart_dev_mu.diff` (`rpibtmu`) stay. Documents name the FreeBSD PR where a fix is filed ([301946](https://bugs.freebsd.org/bugzilla/show_bug.cgi?id=301946), [301948](https://bugs.freebsd.org/bugzilla/show_bug.cgi?id=301948), [301949](https://bugs.freebsd.org/bugzilla/show_bug.cgi?id=301949), [301955](https://bugs.freebsd.org/bugzilla/show_bug.cgi?id=301955), [301956](https://bugs.freebsd.org/bugzilla/show_bug.cgi?id=301956)) and describe the change in words where it is not.

### Fixed

- `drivers/bluetooth/tools/Makefile`: the userland tools no longer get `-I../driver`, so the kernel `machine` symlink of a module build cannot mix SYSDIR headers into them. The three headers they need are copied to `tools/inc/`.

## [1.0.0] - 2026-12-14

### Added

- `VERSION`: the one place of the version, `1.0.0`. Every module Makefile reads it through `common/version.mk` and every module carries it as `rpi-drivers-version=1.0.0` (`common/rpi_version.c`); `hw.cywfm.version` and `tools/package.sh` of wifi use it, the README badges show it. `tests/test_versions.sh`, part of `make test`, fails when a version in the tree differs from it.
- The six driver repositories in one place, with full history: `drivers/wifi`, `bluetooth`, `audio`, `soc`, `rp1` and `fan`. Old tags are now `<driver>-<version>`.
- One `Makefile` for all drivers: `make`, `make <driver>`, `make BOARD=<board>`, `make install`, `make test`.
- The open issues of the old repositories, each with the label of its driver.
- `common/`: one list of boards, one way to find the running board and one set of checks for the Pi 5 boot firmware, used by all six drivers. One copy of the host test helpers.
- `docs/`: style rules and a description of the shared code.

### Changed

- `make -j` works: a `cd` in one command line no longer leaks into the next line of the same target (audio, bluetooth, soc, rp1, fan, wifi and the top `Makefile`). `tests/test_makefiles.sh`, part of `make test`, checks it.
- `common/rpi_board.[ch]`: the board list also has the Compute Module 5 and the Pi 500, with `rpiBoardCompatible()`, `rpiBoardByCompatible()` and `rpiBoardProduct()`. `rpiBoardByFdt()` still returns the same boards as before. `drivers/wifi` takes its board names from this list.
- `common/fetch-firmware.sh`: one firmware download script for wifi and bluetooth. `drivers/wifi/tools/fetch-firmware.sh` and `drivers/bluetooth/tools/fetch-firmware.sh` stay as thin wrappers that run it, so every command line works as before. A copy in `firmware/` whose sum does not match is now downloaded again in wifi too (it was an error before); a download is still used only when its sum matches.
- All drivers share one version from now on: 1.0.0, tagged `v1.0.0`. It is above the last version of every old repository (wifi 0.22.21-t98, audio 0.3.0, soc 0.2.0, rp1 0.2.0, bluetooth 0.1.0, fan 0.1.0).

### Removed

- `drivers/audio/ports`: the port is in spagu/freebsd-ports.
