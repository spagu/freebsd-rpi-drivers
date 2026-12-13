# FreeBSD drivers for the Raspberry Pi

[![License: BSD-2-Clause](https://img.shields.io/badge/license-BSD--2--Clause-blue.svg)](LICENSE)
[![Platform: FreeBSD 15](https://img.shields.io/badge/platform-FreeBSD%2015-red.svg)](https://www.freebsd.org/)

Kernel modules for the parts of a Raspberry Pi that stock FreeBSD does not drive. Each driver is a separate module with its own manual pages, tests and releases.

| Directory | What it drives | Boards |
| --- | --- | --- |
| [drivers/wifi](drivers/wifi) | on-board Wi-Fi (`cywfm`) | Pi 5, Pi 4, Pi 3 B, Zero 2 W |
| [drivers/bluetooth](drivers/bluetooth) | on-board Bluetooth (`ng_h4`, `rpi5bt`) | Pi 5, Pi 4, Pi 3 B, Zero 2 W |
| [drivers/audio](drivers/audio) | 3.5 mm jack and I2S (`vchiq`, `bcm2835_audio`, `bcm2835_pwmaudio`, `bcm2835_i2s`) | Pi 4, Pi 3 B, Pi 2 B v1.1, Zero 2 W |
| [drivers/soc](drivers/soc) | temperature, CPU clock, watchdog, random numbers, power domains, SPI1, I2C slave | Pi 5, Pi 4, Pi 3 B, Pi 2 B v1.1, Zero 2 W |
| [drivers/rp1](drivers/rp1) | Ethernet, GPIO, I2C, SPI, UART and PWM of the RP1 chip | Pi 5 |
| [drivers/fan](drivers/fan) | the official fan (`rp1fan`) | Pi 5 |

## Build

On a Raspberry Pi with FreeBSD 15 and the kernel sources in `/usr/src`:

```sh
make BOARD=pi5             # build the drivers for one board
make install BOARD=pi5     # build and install them, as root
make fan                   # build one driver
```

`BOARD` is `pi5`, `pi4`, `pi3`, `zero2w` or `pi2`; without it, every driver is built. Modules are not loaded by `make install`: each driver's README says how to load and set it up.

`make test` runs the host tests, also on other systems.

Setup guides and the list of what works on which board: [freebsd.tradik.com/rpi](https://freebsd.tradik.com/rpi/).

## Releases

Tags are `<driver>-<version>`, for example `soc-0.2.0`.

## History

The drivers came from six repositories. `git log --follow` and `git blame` reach their first commits. In commit messages, `freebsd-rpi-soc#3` means issue 3 of that old repository. [tools/import-history.sh](tools/import-history.sh) brings in commits that still land there.

## License

BSD-2-Clause, see [LICENSE](LICENSE). The firmware files in `drivers/wifi` and `drivers/bluetooth` are under their vendors' licences.
