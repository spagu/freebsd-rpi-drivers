/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* Host tests for common/rpi_board.c. */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "check.h"
#include "rpi_board.h"

static bool
matchName(const char *compat, void *arg)
{

	return (strcmp(compat, (const char *)arg) == 0);
}

static bool
matchNone(const char *compat, void *arg)
{

	(void)compat;
	(void)arg;
	return (false);
}

static void
testByProduct(void)
{

	CHECK(rpiBoardByProduct("Raspberry Pi 5 Model B") == RPI_BOARD_PI5);
	CHECK(rpiBoardByProduct("Raspberry Pi 5 Model B ") ==
	    RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByProduct("Raspberry Pi 5 Model B Rev 1.0") ==
	    RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByProduct("Raspberry Pi 5") == RPI_BOARD_UNKNOWN);
	/* The other boards have no SMBIOS, so their names match nothing. */
	CHECK(rpiBoardByProduct("Raspberry Pi 4 Model B") ==
	    RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByProduct("raspberrypi,5-model-b") ==
	    RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByProduct("") == RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByProduct(NULL) == RPI_BOARD_UNKNOWN);
}

static void
testByFdt(void)
{
	static const struct {
		const char	*compatible;
		enum rpiBoard	board;
	} cases[] = {
		{ "raspberrypi,5-model-b", RPI_BOARD_UNKNOWN },
		{ "raspberrypi,4-model-b", RPI_BOARD_PI4 },
		{ "raspberrypi,model-zero-2-w", RPI_BOARD_ZERO2W },
		{ "raspberrypi,3-model-b", RPI_BOARD_PI3 },
		{ "raspberrypi,2-model-b", RPI_BOARD_PI2 },
		{ "raspberrypi,3-model-b-plus", RPI_BOARD_UNKNOWN },
		{ "Raspberry Pi 5 Model B", RPI_BOARD_UNKNOWN },
	};
	size_t i;

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		CHECK(rpiBoardByFdt(matchName,
		    (void *)(uintptr_t)cases[i].compatible) ==
		    cases[i].board);
	CHECK(rpiBoardByFdt(matchNone, NULL) == RPI_BOARD_UNKNOWN);
}

static void
testCompatible(void)
{
	static const struct {
		enum rpiBoard	board;
		const char	*compatible;
		const char	*product;
	} cases[] = {
		{ RPI_BOARD_PI5, "raspberrypi,5-model-b",
		    "Raspberry Pi 5 Model B" },
		{ RPI_BOARD_PI4, "raspberrypi,4-model-b", NULL },
		{ RPI_BOARD_ZERO2W, "raspberrypi,model-zero-2-w", NULL },
		{ RPI_BOARD_PI3, "raspberrypi,3-model-b", NULL },
		{ RPI_BOARD_PI2, "raspberrypi,2-model-b", NULL },
		{ RPI_BOARD_CM5, "raspberrypi,5-compute-module", NULL },
		{ RPI_BOARD_PI500, "raspberrypi,500", NULL },
	};
	size_t i;

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		CHECK(strcmp(rpiBoardCompatible(cases[i].board),
		    cases[i].compatible) == 0);
		CHECK(rpiBoardByCompatible(cases[i].compatible) ==
		    cases[i].board);
		if (cases[i].product == NULL)
			CHECK(rpiBoardProduct(cases[i].board) == NULL);
		else
			CHECK(strcmp(rpiBoardProduct(cases[i].board),
			    cases[i].product) == 0);
	}
	CHECK(rpiBoardCompatible(RPI_BOARD_UNKNOWN) == NULL);
	CHECK(rpiBoardProduct(RPI_BOARD_UNKNOWN) == NULL);
	CHECK(rpiBoardByCompatible("raspberrypi,400") == RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByCompatible("raspberrypi,4-model-b-x") ==
	    RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByCompatible("") == RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByCompatible(NULL) == RPI_BOARD_UNKNOWN);
	/* The device tree search skips the boards that boot without one. */
	CHECK(rpiBoardByFdt(matchName, (void *)(uintptr_t)
	    "raspberrypi,5-compute-module") == RPI_BOARD_UNKNOWN);
	CHECK(rpiBoardByFdt(matchName, (void *)(uintptr_t)
	    "raspberrypi,500") == RPI_BOARD_UNKNOWN);
}

static void
testName(void)
{

	CHECK(strcmp(rpiBoardName(RPI_BOARD_PI5),
	    "Raspberry Pi 5 Model B") == 0);
	CHECK(strcmp(rpiBoardName(RPI_BOARD_ZERO2W),
	    "Raspberry Pi Zero 2 W") == 0);
	CHECK(strcmp(rpiBoardName(RPI_BOARD_UNKNOWN), "unknown board") == 0);
}

static void
testRevision(void)
{

	CHECK(rpiPi5RevisionOk("0000000000D04170"));
	CHECK(rpiPi5RevisionOk("0000000000d04170"));
	CHECK(rpiPi5RevisionOk("D04170"));
	CHECK(rpiPi5RevisionOk("C04170"));	/* 4 GB */
	CHECK(rpiPi5RevisionOk("b04171"));
	CHECK(!rpiPi5RevisionOk("D04180"));	/* CM5 */
	CHECK(!rpiPi5RevisionOk("D04190"));	/* 500 */
	CHECK(!rpiPi5RevisionOk("D041A0"));	/* CM5 Lite */
	CHECK(!rpiPi5RevisionOk("c03115"));	/* Pi 4 Model B */
	CHECK(!rpiPi5RevisionOk("902120"));	/* Zero 2 W */
	CHECK(!rpiPi5RevisionOk("504170"));	/* old-style flag clear */
	CHECK(!rpiPi5RevisionOk("0000000100D04170"));	/* above 32 bits */
	CHECK(!rpiPi5RevisionOk("00000000000D04170"));	/* 17 digits */
	CHECK(!rpiPi5RevisionOk("D04170 "));
	CHECK(!rpiPi5RevisionOk("d04 70"));
	CHECK(!rpiPi5RevisionOk("D0417G"));
	CHECK(!rpiPi5RevisionOk("d0417g"));
	CHECK(!rpiPi5RevisionOk("0x0D04170"));
	CHECK(!rpiPi5RevisionOk(""));
	CHECK(!rpiPi5RevisionOk(NULL));
}

static void
testFirmware(void)
{

	CHECK(rpiPi5FirmwareKnown("worproject", "v0.3"));
	CHECK(!rpiPi5FirmwareKnown("worproject", "v0.4"));
	CHECK(!rpiPi5FirmwareKnown("someone", "v0.3"));
	CHECK(!rpiPi5FirmwareKnown(NULL, "v0.3"));
	CHECK(!rpiPi5FirmwareKnown("worproject", NULL));
}

int
main(void)
{

	testByProduct();
	testByFdt();
	testCompatible();
	testName();
	testRevision();
	testFirmware();
	return (CHECK_DONE("test_rpi_board"));
}
