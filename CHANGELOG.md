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
- All drivers share one version from now on. The first release here will be 1.0.0, tagged `v1.0.0`.

### Removed

- `drivers/audio/ports`: the port is in spagu/freebsd-ports.
