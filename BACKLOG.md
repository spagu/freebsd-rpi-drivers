# Backlog

One row is one session. Rows for a single driver stay in the BACKLOG.md of its directory.

- Build: one top `Makefile`: `make` (all drivers), `make wifi` (one), `make BOARD=pi5` (the drivers of one board), `make install`, `make test`. One `.ko` and one package per driver, no combined module. One `docs/STYLE.md`. Build against 15.1, 15.2 (arm64 and armv7) and 16. Each agent works in its own git worktree. M, Opus
- Users of the code: run `tools/import-history.sh` a last time, then point `scripts/components.conf`, the ports and the package scripts of freebsd-rpi-images and the links and `tools/repos.json` of freebsd-raspberry here; build packages and images, load the modules on all five boards. Move the open issues, link here from the old READMEs, archive the old repositories (needs the owner's consent), delete the import script. L, Opus
- Shared code: move board detection (`cywfm_board.c`, `rpisoc_board.c`, `rp1fan.c`, `rpi5bt.c`, `bcm2835_pwmaudio.c`, `rp1eth_mbox.c`) to `common/`, compiled into each module, one driver per commit with its tests and a load on a board. Also one copy of the test helpers (`check.h`, `coverage.sh`, `lib.sh`, `fetch-firmware.sh`). M, Opus
- Package `freebsd-rpi-drivers` that installs all driver packages. S, Sonnet
