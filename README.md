<h1 align="center">freebsd-rpi-drivers</h1>

<p align="center"><b>FreeBSD drivers for the Raspberry Pi</b>: Wi-Fi, Bluetooth, audio, the SoC blocks, the RP1 chip and the fan.</p>

<p align="center">
  <img alt="FreeBSD 15, arm64 and armv7" src="https://img.shields.io/badge/FreeBSD-15%20arm64%20%C2%B7%20armv7-AB2B28?style=flat-square&labelColor=1f2328&logo=freebsd&logoColor=white">
  <img alt="Raspberry Pi 5, 4, 3 B, 2 B and Zero 2 W" src="https://img.shields.io/badge/Raspberry%20Pi-5%20%C2%B7%204%20%C2%B7%203%20B%20%C2%B7%202%20B%20%C2%B7%20Zero%202%20W-C51A4A?style=flat-square&labelColor=1f2328&logo=raspberrypi&logoColor=white">
  <img alt="Six drivers" src="https://img.shields.io/badge/drivers-6-3D7EBB?style=flat-square&labelColor=1f2328">
  <img alt="Version 1.0.0" src="https://img.shields.io/badge/version-1.0.0-1A7F37?style=flat-square&labelColor=1f2328">
  <a href="https://freebsd.tradik.com/rpi/"><img alt="Setup guides at freebsd.tradik.com" src="https://img.shields.io/badge/guides-freebsd.tradik.com-0A7EA4?style=flat-square&labelColor=1f2328"></a>
  <a href="LICENSE"><img alt="Licence BSD-2-Clause" src="https://img.shields.io/badge/licence-BSD--2--Clause-6E7781?style=flat-square&labelColor=1f2328"></a>
</p>

Kernel modules for the parts of a Raspberry Pi that stock FreeBSD does not drive. Each driver is a separate module with its own manual pages, tests and releases.

| Driver | What it drives | Boards | Setup |
| --- | --- | --- | --- |
| [drivers/wifi](drivers/wifi) | on-board Wi-Fi (`cywfm`) | Pi 5, Pi 4, Pi 3 B, Zero 2 W | [README](drivers/wifi/README.md) |
| [drivers/bluetooth](drivers/bluetooth) | on-board Bluetooth (`ng_h4`, `rpi5bt`) | Pi 5, Pi 4, Pi 3 B, Zero 2 W | [README](drivers/bluetooth/README.md) |
| [drivers/audio](drivers/audio) | 3.5 mm jack and I2S (`vchiq`, `bcm2835_audio`, `bcm2835_pwmaudio`, `bcm2835_i2s`) | Pi 4, Pi 3 B, Pi 2 B v1.1, Zero 2 W | [README](drivers/audio/README.md) |
| [drivers/soc](drivers/soc) | temperature, CPU clock, watchdog, random numbers, power domains, SPI1, I2C slave | Pi 5, Pi 4, Pi 3 B, Pi 2 B v1.1, Zero 2 W | [README](drivers/soc/README.md) |
| [drivers/rp1](drivers/rp1) | Ethernet, GPIO, I2C, SPI, UART and PWM of the RP1 chip | Pi 5 | [README](drivers/rp1/README.md) |
| [drivers/fan](drivers/fan) | the official fan (`rp1fan`) | Pi 5 | [README](drivers/fan/README.md) |

## Build

On a Raspberry Pi with FreeBSD 15 and the kernel sources in `/usr/src`:

```sh
make BOARD=pi5             # build the drivers for one board
make install BOARD=pi5     # build and install them, as root
make fan                   # build one driver
```

`BOARD` is `pi5`, `pi4`, `pi3`, `zero2w` or `pi2`; without it, every driver is built. `make -j4` works. Modules are not loaded by `make install`: each driver's README says how to load and set it up.

The kernel tree must be the release of the running kernel. Compare `uname -K` with `grep '#define __FreeBSD_version' /usr/src/sys/sys/param.h`: the first four digits (release) must agree. If `/usr/src` holds another release, point the build at the right tree with `make SYSDIR=/path/to/src/sys`. `make` and `tools/drivers.sh` stop with a message naming `SYSDIR` when the release differs; building a single driver directly in its directory (`cd drivers/fan && make SYSDIR=...`) does not check.

`make test` runs the host tests, also on other systems.

`tools/drivers.sh build|install|test|clean [driver|board ...]` runs one target in several drivers; `-k` goes on after a failure, lists the failed drivers at the end and exits 1.

Setup guides and the list of what works on which board: [freebsd.tradik.com/rpi](https://freebsd.tradik.com/rpi/).

## Shared code

[common/](common) holds what several drivers need: the list of boards, how the running board is found, and the checks of the Pi 5 boot firmware. Each module compiles these files in, so the modules do not depend on each other. Host test helpers are in [common/tests](common/tests). More in [docs/common.md](docs/common.md); the writing and coding rules are in [docs/STYLE.md](docs/STYLE.md).

[firmware/](firmware/README.md) holds the vendor firmware of the Wi-Fi chip and the Bluetooth radio, with what each file is for and its licence.

## Releases

All drivers share one version, written once in [VERSION](VERSION), and a release is one tag `v<version>` for the whole repository. Every module carries it as `rpi-drivers-version=<version>` (`strings module.ko | grep rpi-drivers-version`). The first release here is 1.0.0, above the last version of every old repository, so no package sees its version go down. The older tags (`wifi-0.22.20` and the like) stay as they are.

[CHANGELOG.md](CHANGELOG.md) lists each release; the driver changelogs hold the details.

## History

The drivers came from six repositories. `git log --follow` and `git blame` reach their first commits. In commit messages, `freebsd-rpi-soc#3` means issue 3 of that old repository. [tools/import-history.sh](tools/import-history.sh) brings in commits that still land there.

## Support

The drivers are free to use. Sponsors are welcome: [buymeacoffee.com/spagu](https://buymeacoffee.com/spagu) and [thanks.dev/spagu](https://thanks.dev/spagu).

## License

BSD-2-Clause, see [LICENSE](LICENSE). The files in [firmware/](firmware/README.md) are under their vendors' licences.
