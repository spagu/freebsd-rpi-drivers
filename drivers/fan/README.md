# freebsd-rpi-fan

![FreeBSD 15.0 tested](https://img.shields.io/badge/FreeBSD%2015.0-tested-2DA44E?style=flat-square&labelColor=1f2328&logo=freebsd&logoColor=white)
![FreeBSD 15.1 tested](https://img.shields.io/badge/FreeBSD%2015.1-tested-2DA44E?style=flat-square&labelColor=1f2328&logo=freebsd&logoColor=white)
![Raspberry Pi 5](https://img.shields.io/badge/Raspberry%20Pi-5-C51A4A?style=flat-square&labelColor=1f2328&logo=raspberrypi&logoColor=white)
![Version 0.1.0](https://img.shields.io/badge/version-0.1.0-3D7EBB?style=flat-square&labelColor=1f2328)
![Host test coverage 100%](https://img.shields.io/badge/host%20tests-100%25%20coverage-2DA44E?style=flat-square&labelColor=1f2328)
![Licence BSD-2-Clause](https://img.shields.io/badge/licence-BSD--2--Clause-6E7781?style=flat-square&labelColor=1f2328)

`rp1fan` is a FreeBSD kernel module that runs the cooling fan of a Raspberry Pi 5 according to the CPU temperature.

FreeBSD has no driver for the fan output of the Pi 5, so a fan on the FAN connector stays off. `rp1fan` reads the SoC temperature once a second and sets the fan speed through the RP1 chip. It works with the GENERIC kernel started through UEFI firmware, and needs no device tree.

## Supported releases

| Release | Board | Status |
|---|---|---|
| FreeBSD 15.0-RELEASE arm64, GENERIC (`releng/15.0-n280995-7aedc8de6446`) | Raspberry Pi 5 Model B | tested 2026-11-29 |
| FreeBSD 15.1-RELEASE-p7 arm64, GENERIC | Raspberry Pi 5 Model B | tested 2026-12-13 |

## Where the fan plugs in

![Top view of a Raspberry Pi 5: the FAN connector is at the top right, between the 40-pin header and the USB 2.0 ports](docs/fan-connector.svg)

The fan goes into the 4-pin FAN socket between the end of the 40-pin header and the USB 2.0 ports. The plug fits one way.

## What it does

| Temperature | Level | Speed (0-255) |
|---|---|---|
| below 50 °C | 0 | 0, fan stopped |
| from 50 °C | 1 | 75 |
| from 60 °C | 2 | 125 |
| from 67.5 °C | 3 | 175 |
| from 75 °C | 4 | 250 |

These are the values the Raspberry Pi documentation gives for this fan. A level is left again 5 °C below its threshold. All of it can be changed at run time.

- **No valid sensor reading:** the fan runs at full speed, and the kernel log says so once.
- **After `kldunload`:** the fan is left at full speed, because nothing watches the temperature any more.
- **Wrong machine:** the module loads only when the SMBIOS product name is `Raspberry Pi 5 Model B` and the RP1 chip answers with its identifier. Otherwise it writes to no register and refuses to load.

## Build and install

On the board, as root (`su -`; the FreeBSD Raspberry Pi image has no `sudo`), with the kernel sources of the running release in `/usr/src`:

```sh
make install                              # builds rp1fan.ko and copies it to /boot/modules
sysrc kld_list+=rp1fan                    # load at every boot
kldload rp1fan
```

The kernel log then shows one line:

```
rp1fan: RP1 at 0x1f00000000, 48.5 C, level 0, speed 0
```

To uninstall, run `make deinstall` and `sysrc kld_list-=rp1fan`. `make load`, `make status` and `make unload` are shortcuts for `kldload` from the build directory, `sysctl hw.rp1fan` and `kldunload`. `DESTDIR` and `MODDIR` change where `make install` puts the file.

## Sysctls

| Name | Access | Meaning | Default |
|---|---|---|---|
| `hw.rp1fan.temp` | read | CPU temperature, milli-°C (last valid reading) | |
| `hw.rp1fan.state` | read | level in effect, 0-4 | |
| `hw.rp1fan.speed` | read | speed in effect, 0-255 | |
| `hw.rp1fan.rpm` | read | fan speed as the RP1 chip reports it | |
| `hw.rp1fan.sensor_ok` | read | 1 if the last sensor reading was valid | |
| `hw.rp1fan.invalid_reads` | read | sensor readings that were not valid | |
| `hw.rp1fan.trip0` .. `trip3` | write | threshold of level 1 .. 4, milli-°C, 0-120000 | 50000, 60000, 67500, 75000 |
| `hw.rp1fan.speed0` .. `speed3` | write | speed of level 1 .. 4, 0-255 | 75, 125, 175, 250 |
| `hw.rp1fan.hyst0` .. `hyst3` | write | hysteresis of level 1 .. 4, milli-°C, 0-20000 | 5000 |
| `hw.rp1fan.hyst` | write | sets `hyst0` .. `hyst3` to one value; reads as `hyst0` | 5000 |
| `hw.rp1fan.manual` | write | fixed speed 0-255, or -1 to follow the temperature | -1 |

Values outside the ranges are refused. To keep the fan turning at all times, set `trip0` to 0. Settings that should survive a restart go into `/etc/sysctl.conf`, for example `hw.rp1fan.trip0=45000`; they are applied at boot once `kld_list` has loaded the module.

A level is left once the temperature is more than its hysteresis below its threshold. A wide `hyst0` keeps the fan from starting and stopping around 50 °C, and a narrow `hyst3` lets it slow down sooner after a peak. In `/etc/sysctl.conf`, `hyst` goes above the single levels, because it overwrites them:

```
hw.rp1fan.hyst=3000
hw.rp1fan.hyst0=8000
```

A manual speed wins over everything, a missing sensor reading included; set it back to -1 after use.

Two settings are read from the kernel environment when the module loads (`kenv` before `kldload`):

| Name | Meaning | Default |
|---|---|---|
| `hw.rp1fan.rp1_base` | physical address of the RP1 peripherals | `0x1f00000000` |
| `hw.rp1fan.force` | 1 loads the module although the board or the chip identifier is not the expected one | 0 |

## Tests

```sh
make test        # host tests, any machine with a C compiler
make coverage    # the same, and fails below 100% line or branch coverage
```

| File | Tested by | Coverage |
|---|---|---|
| `driver/rp1fan_logic.c` (board, sensor, levels, speeds) | `tests/test_logic.c` | 100% lines, 100% branches |
| `driver/rp1fan_hw.c` (register sequences, run on arrays) | `tests/test_hw.c` | 100% lines, 100% branches |
| `driver/rp1fan.c`, `rp1fan_map.c`, `rp1fan_sysctl.c` (kernel glue) | on the board, below | not measured |

On the board, FreeBSD 15.1-RELEASE-p7, 2026-12-13:

| Step | Result |
|---|---|
| `make install` | builds with the kernel's `-Werror`, no warnings; module in `/boot/modules` |
| `kldload` | `rp1fan: RP1 at 0x1f00000000, 46.8 C, level 0, speed 0` |
| `hw.rp1fan.manual` = 255, 125, 75, 0 | `hw.rp1fan.rpm` = 10063, 6291, 3761, 0 |
| values out of range for `manual`, `speed0`, `speed3`, `trip0`, `trip3`, `hyst`, `hyst0` .. `hyst3` | refused, `Invalid argument` |
| `trip0` set below the temperature | level 1, speed 75, 3425 RPM |
| all thresholds set 3 °C above the temperature at level 4, `hyst` 6000 | level 4 stays |
| then `hyst3`, `hyst2`, `hyst1`, `hyst0` set to 200 in turn | level 3, 2, 1, 0 |
| `hyst` = 3000 | `hyst0` .. `hyst3` = 3000 |
| `kldunload` | `rp1fan: unloaded, fan left at full speed` |
| unload and load again | 10 of 10 |
| restart with `kld_list` and `trip0` in `/etc/sysctl.conf` | module loaded, `trip0` applied |

## Layout

| Path | What |
|---|---|
| [driver/](driver/) | the module: `rp1fan_reg.h` registers, `rp1fan_logic.c` decisions, `rp1fan_hw.c` register sequences, `rp1fan_map.c` mapping, `rp1fan_sysctl.c` sysctl tree, `rp1fan.c` module events and timer |
| [tests/](tests/) | host tests |
| [patches/upstream/](patches/upstream/) | patches for another project's fan modules, below |
| [CHANGELOG.md](CHANGELOG.md) | history |

## Patches for aphor/FreeBSD15-RPi5-modules

That repository has two fan modules of its own, `bcm2712` and `rpi5`. Three fixes for them are kept here as patch files, one commit each on top of its commit `ecacf2b`. They are tested on a Raspberry Pi 5 under FreeBSD 15.1, except for an actual invalid sensor reading.

| Patch | What it changes |
|---|---|
| [rpi5-sysctl-range-checks.patch](patches/upstream/rpi5-sysctl-range-checks.patch) | registers the existing range-check handlers for `hw.rpi5.fan.*` |
| [thermal-invalid-reading.patch](patches/upstream/thermal-invalid-reading.patch) | an invalid sensor reading returns `EIO` and is counted; `rpi5` then goes to the top level |
| [rpi5-threshold-mapping.patch](patches/upstream/rpi5-threshold-mapping.patch) | threshold N selects speed N, fan stopped below `temp0` |

```sh
git checkout -b <name> ecacf2b && git am <patch>
```

## Licence

BSD-2-Clause, see [LICENSE](LICENSE).
