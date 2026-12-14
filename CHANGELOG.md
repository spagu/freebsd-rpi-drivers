# Changelog

Changes to the repository as a whole. Each driver has its own changelog in its directory.

## [Unreleased]

### Added

- The six driver repositories in one place, with full history: `drivers/wifi`, `bluetooth`, `audio`, `soc`, `rp1` and `fan`. Old tags are now `<driver>-<version>`.
- One `Makefile` for all drivers: `make`, `make <driver>`, `make BOARD=<board>`, `make install`, `make test`.
- The open issues of the old repositories, each with the label of its driver.
- `common/`: one list of boards, one way to find the running board and one set of checks for the Pi 5 boot firmware, used by all six drivers. One copy of the host test helpers.
- `docs/`: style rules and a description of the shared code.

### Changed

- `make -j` works: a `cd` in one command line no longer leaks into the next line of the same target (audio, bluetooth, soc, rp1, fan, wifi and the top `Makefile`). `tests/test_makefiles.sh`, part of `make test`, checks it.
- `common/rpi_board.[ch]`: the board list also has the Compute Module 5 and the Pi 500, with `rpiBoardCompatible()`, `rpiBoardByCompatible()` and `rpiBoardProduct()`. `rpiBoardByFdt()` still returns the same boards as before. `drivers/wifi` takes its board names from this list.
- `common/fetch-firmware.sh`: one firmware download script for wifi and bluetooth. `drivers/wifi/tools/fetch-firmware.sh` and `drivers/bluetooth/tools/fetch-firmware.sh` stay as thin wrappers that run it, so every command line works as before. A copy in `firmware/` whose sum does not match is now downloaded again in wifi too (it was an error before); a download is still used only when its sum matches.
- All drivers share one version from now on. The first release here will be 1.0.0, tagged `v1.0.0`.

### Removed

- `drivers/audio/ports`: the port is in spagu/freebsd-ports.
