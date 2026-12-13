# Backlog

One row is one session. This file is for the repository as a whole; each driver has its own plan in `BACKLOG_<driver>.md` (local, not in git).

- Build: compile every driver on a board with `make BOARD=...` against 15.1, 15.2 (arm64 and armv7) and 16; one `docs/STYLE.md` for all drivers. M, Opus
- Users of the code: run `tools/import-history.sh` a last time, then point `scripts/components.conf`, the ports and the package scripts of freebsd-rpi-images and the links and `tools/repos.json` of freebsd-raspberry here; build packages and images, load the modules on all five boards. Move the last open issues (audio), point the issue links of the old READMEs here, link here from the old READMEs, archive the old repositories (needs the owner's consent), delete the import script. Copy `BACKLOG.md`, `tasks/`, `data/` and `freebsd-reports/` of the old checkouts again, agents still write there. L, Opus
- Shared code: move board detection (`cywfm_board.c`, `rpisoc_board.c`, `rp1fan.c`, `rpi5bt.c`, `bcm2835_pwmaudio.c`, `rp1eth_mbox.c`) to `common/`, compiled into each module, one driver per commit with its tests and a load on a board. Also one copy of the test helpers (`check.h`, `coverage.sh`, `lib.sh`, `fetch-firmware.sh`). M, Opus
- Package `freebsd-rpi-drivers` that installs all driver packages. S, Sonnet
