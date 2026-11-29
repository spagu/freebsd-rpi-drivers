# Changelog

## 0.1.0 (unreleased)

Tested on a Raspberry Pi 5 Model B under FreeBSD 15.0-RELEASE arm64 on 2026-11-29: build, load, fan speeds, range checks, unload, start at boot. Results are in the README, section Tests. FreeBSD 15.1: test pending.

### Added

- `rp1fan`, a kernel module for the Raspberry Pi 5 fan: SoC temperature once a second, four levels with hysteresis, fan stopped below the first threshold, full speed without a valid sensor reading and after unload, a check of the board and of the RP1 chip before any register is written, `hw.rp1fan` sysctl tree with range checks.
- Host tests for the logic and the register sequences, 100% line and branch coverage; `make coverage` fails below that.
- `docs/fan-connector.svg`: where the fan plugs in.
- `patches/upstream/`: three patches for the fan modules of `aphor/FreeBSD15-RPi5-modules` (sysctl range checks, invalid sensor reading, threshold mapping); not compiled.
- `Makefile`, `LICENSE` (BSD-2-Clause), `README.md`, `.gitignore`.
