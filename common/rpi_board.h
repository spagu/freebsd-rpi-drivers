/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * The Raspberry Pi boards the drivers know, and the rules for the boot
 * firmware of the Pi 5.  No kernel dependencies: rpi_board.c is compiled
 * into the modules and into the host tests.  rpi_detect.h has the kernel
 * side, which finds the running board.
 *
 * What a driver does on a board is in the driver's own profile table.
 */

#ifndef _RPI_BOARD_H_
#define	_RPI_BOARD_H_

#ifdef _KERNEL
#include <sys/types.h>
#else
#include <stdbool.h>
#include <stdint.h>
#endif

enum rpiBoard {
	RPI_BOARD_UNKNOWN = 0,
	RPI_BOARD_PI4,
	RPI_BOARD_ZERO2W,
	RPI_BOARD_PI5,
	RPI_BOARD_PI3,
	RPI_BOARD_PI2,		/* v1.1, BCM2836, armv7 */
};

/* "Raspberry Pi 5 Model B"; "unknown board" for RPI_BOARD_UNKNOWN. */
const char	*rpiBoardName(enum rpiBoard board);

/*
 * The board with this SMBIOS product name, which must match exactly.
 * Only the Pi 5 boots through a firmware that has one.  product may be
 * NULL.
 */
enum rpiBoard	rpiBoardByProduct(const char *product);

/*
 * The first board whose device tree name isCompatible() accepts.
 * arg is passed through.  Never the Pi 5: the drivers know it only as
 * it boots today, through UEFI and ACPI.
 */
enum rpiBoard	rpiBoardByFdt(bool (*isCompatible)(const char *, void *),
		    void *arg);

/*
 * Whether sku is the revision code of a Pi 5 Model B.  The UEFI firmware
 * writes the code into the SMBIOS SKU, in up to 16 hex digits.
 */
bool		rpiPi5RevisionOk(const char *sku);

/*
 * Whether this UEFI firmware release of the Pi 5 was checked: what it
 * does to the pins and what its ACPI tables say.  A driver that writes
 * to pins by address asks this first.  Check a new release before adding
 * it to the list in rpi_board.c.
 */
bool		rpiPi5FirmwareKnown(const char *vendor, const char *version);

#endif /* _RPI_BOARD_H_ */
