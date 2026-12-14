/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* Board names and the Pi 5 firmware rules.  See rpi_board.h. */

#ifdef _KERNEL
#include <sys/param.h>
#include <sys/systm.h>
#else
#include <stddef.h>
#include <string.h>
#endif

#include "rpi_board.h"

#define	REV_NEW_STYLE	(1u << 23)	/* revision code flag */
#define	REV_TYPE(code)	(((code) >> 4) & 0xffu)
#define	REV_TYPE_PI5	0x17u		/* 0x18 CM5, 0x19 500, 0x1a CM5 Lite */
#define	SKU_MAX_DIGITS	16		/* the firmware writes 16 */

#ifndef nitems
#define	nitems(x)	(sizeof(x) / sizeof((x)[0]))
#endif

static const struct {
	enum rpiBoard	board;
	const char	*name;
	const char	*product;	/* SMBIOS, or NULL */
	const char	*compatible;	/* device tree name */
	bool		byFdt;		/* rpiBoardByFdt() may return it */
} rpiBoards[] = {
	{ RPI_BOARD_PI5, "Raspberry Pi 5 Model B",
	    "Raspberry Pi 5 Model B", "raspberrypi,5-model-b", false },
	{ RPI_BOARD_PI4, "Raspberry Pi 4 Model B",
	    NULL, "raspberrypi,4-model-b", true },
	{ RPI_BOARD_ZERO2W, "Raspberry Pi Zero 2 W",
	    NULL, "raspberrypi,model-zero-2-w", true },
	{ RPI_BOARD_PI3, "Raspberry Pi 3 Model B",
	    NULL, "raspberrypi,3-model-b", true },
	{ RPI_BOARD_PI2, "Raspberry Pi 2 Model B",
	    NULL, "raspberrypi,2-model-b", true },
	{ RPI_BOARD_CM5, "Raspberry Pi Compute Module 5",
	    NULL, "raspberrypi,5-compute-module", false },
	{ RPI_BOARD_PI500, "Raspberry Pi 500",
	    NULL, "raspberrypi,500", false },
};

static const struct {
	const char	*vendor;
	const char	*version;
} rpiPi5Firmware[] = {
	{ "worproject", "v0.3" },
};

/* A reported string (may be NULL) equals the expected one. */
static bool
rpiStrEq(const char *reported, const char *expected)
{

	return (reported != NULL && expected != NULL &&
	    strcmp(reported, expected) == 0);
}

const char *
rpiBoardName(enum rpiBoard board)
{
	size_t i;

	for (i = 0; i < nitems(rpiBoards); i++)
		if (rpiBoards[i].board == board)
			return (rpiBoards[i].name);
	return ("unknown board");
}

const char *
rpiBoardCompatible(enum rpiBoard board)
{
	size_t i;

	for (i = 0; i < nitems(rpiBoards); i++)
		if (rpiBoards[i].board == board)
			return (rpiBoards[i].compatible);
	return (NULL);
}

enum rpiBoard
rpiBoardByCompatible(const char *compatible)
{
	size_t i;

	for (i = 0; i < nitems(rpiBoards); i++)
		if (rpiStrEq(compatible, rpiBoards[i].compatible))
			return (rpiBoards[i].board);
	return (RPI_BOARD_UNKNOWN);
}

const char *
rpiBoardProduct(enum rpiBoard board)
{
	size_t i;

	for (i = 0; i < nitems(rpiBoards); i++)
		if (rpiBoards[i].board == board)
			return (rpiBoards[i].product);
	return (NULL);
}

enum rpiBoard
rpiBoardByProduct(const char *product)
{
	size_t i;

	for (i = 0; i < nitems(rpiBoards); i++)
		if (rpiStrEq(product, rpiBoards[i].product))
			return (rpiBoards[i].board);
	return (RPI_BOARD_UNKNOWN);
}

enum rpiBoard
rpiBoardByFdt(bool (*isCompatible)(const char *, void *), void *arg)
{
	size_t i;

	for (i = 0; i < nitems(rpiBoards); i++)
		if (rpiBoards[i].byFdt &&
		    isCompatible(rpiBoards[i].compatible, arg))
			return (rpiBoards[i].board);
	return (RPI_BOARD_UNKNOWN);
}

bool
rpiPi5RevisionOk(const char *sku)
{
	uint64_t code = 0;
	size_t i;
	char c;

	if (sku == NULL || sku[0] == '\0')
		return (false);
	for (i = 0; sku[i] != '\0'; i++) {
		if (i == SKU_MAX_DIGITS)
			return (false);
		c = sku[i];
		if (c >= '0' && c <= '9')
			code = code * 16 + (uint64_t)(c - '0');
		else if (c >= 'a' && c <= 'f')
			code = code * 16 + (uint64_t)(c - 'a' + 10);
		else if (c >= 'A' && c <= 'F')
			code = code * 16 + (uint64_t)(c - 'A' + 10);
		else
			return (false);
	}
	return (code <= 0xffffffffu && (code & REV_NEW_STYLE) != 0 &&
	    REV_TYPE(code) == REV_TYPE_PI5);
}

bool
rpiPi5FirmwareKnown(const char *vendor, const char *version)
{
	size_t i;

	for (i = 0; i < nitems(rpiPi5Firmware); i++)
		if (rpiStrEq(vendor, rpiPi5Firmware[i].vendor) &&
		    rpiStrEq(version, rpiPi5Firmware[i].version))
			return (true);
	return (false);
}
