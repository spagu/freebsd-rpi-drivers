# Shared code

`common/` holds code that more than one driver needs. Every module compiles the files in, so no module depends on another one and each still loads alone.

| File | What it has |
| --- | --- |
| `rpi_board.h`, `rpi_board.c` | the list of boards (Pi 2 to Pi 5, Compute Module 5, Pi 500), a board by its SMBIOS product name or device tree name, its device tree name and SMBIOS product name, the revision code check for the Pi 5, the list of checked Pi 5 boot firmware releases |
| `rpi_detect.h`, `rpi_detect.c` | kernel side: the running board, and the SMBIOS strings |
| `version.mk`, `rpi_version.c` | the version of every module: `version.mk` reads `VERSION` at the top of the repository, adds `rpi_version.c` and sets `RPI_VERSION`; the object holds the string `rpi-drivers-version=<version>` |
| `srctree.mk` | included by `version.mk`: stops a build when `SYSDIR` (default `/usr/src/sys`) is another FreeBSD release than the running kernel (`uname -K`), as `tools/drivers.sh` does; skipped for `clean` |
| `fetch-firmware.sh` | takes the firmware files of wifi and bluetooth from the top-level `firmware/`, or downloads them, and checks them against the driver's `tools/firmware.list`; each driver's `tools/fetch-firmware.sh` runs it |
| `tests/check.h`, `tests/coverage.sh` | `CHECK()` for host tests and the coverage limit |

Every module Makefile ends with `.include "${.CURDIR}/<path>/common/version.mk"` before `.include <bsd.kmod.mk>`; a module still builds from its own directory, because the path is relative to the repository.

`rpi_board.c` has no kernel dependencies and is covered by `common/tests`.

## How a board is found

The Pi 5 boots through UEFI firmware with ACPI and has no device tree. It is known by the SMBIOS product name `Raspberry Pi 5 Model B`. The other boards are known by the name at the root of their device tree, such as `raspberrypi,4-model-b`.

What a driver does on a board stays in the driver. `drivers/soc` and `drivers/wifi` each have a table with their own settings for each board.

## Using it in a module

In the module's `Makefile`:

```make
COMMON=	${.CURDIR}/../../../common
.PATH:	${COMMON}
SRCS+=	rpi_board.c rpi_detect.c
CFLAGS+= -I${COMMON}
```

In the code:

```c
#include "rpi_detect.h"

if (rpiBoardDetect() != RPI_BOARD_PI5)
	return (ENXIO);
```

## Adding a board or a firmware release

A new board is one line in `rpiBoards[]` and one value in `enum rpiBoard`, with a test. A new release of the Pi 5 boot firmware goes into `rpiPi5Firmware[]` only after its pin setup and ACPI tables were read on a board, because `drivers/wifi` and `drivers/bluetooth` write to pins when the release is on the list.
