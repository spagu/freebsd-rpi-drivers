/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * Board profiles.  See cywfm_board.h.
 */

#include "cywfm_board.h"

#define	MAX_REV		31

/*
 * The Zero 2 W's device tree carries this table itself (node
 * "firmwares" below the Wi-Fi node, tests/fixtures/zero2w-device-tree.txt): chip
 * 0xa9a6 is the 43436s at revision 1 and the 43436 at revision 2.  The
 * same chip number at revision 1 on other boards is the CYW43438 with
 * other files, so the chip table cannot hold these.  No regulatory file
 * exists for the 43436s in the firmware repository.
 */
static const struct cywfmBoardFw zero2wFw[] = {
	{ 0xa9a6, 1u << 1, "brcmfmac43436s-sdio", false },
	{ 0xa9a6, 1u << 2, "brcmfmac43436-sdio", true },
};

/* The last entry, RPI_BOARD_UNKNOWN, is the fallback. */
static const struct cywfmBoard cywfmBoards[] = {
	{
		.id = RPI_BOARD_ZERO2W,
		.pullUpStart = true,
		.wlOnSocPin = 41,
		.fw = zero2wFw,
		.numFw = sizeof(zero2wFw) / sizeof(zero2wFw[0]),
	},
	{
		/*
		 * BCM2837: the SD card is on the SDHOST controller over GPIO
		 * 48-53 with its own interrupt, the Arasan controller reaches
		 * the chip over GPIO 34-39 and WL_ON is line 1 of the firmware
		 * expander (the board's device tree).  The chip table names
		 * the files of chip 0xa9a6 revision 1 on this board.
		 */
		.id = RPI_BOARD_PI3,
		.wlOnSocPin = -1,
	},
	{
		.id = RPI_BOARD_PI5,
		.wlOnSocPin = -1,
		.hostDriver = "sdhci_acpi",
		.hostMemStart = 0x1001100000ull,
		.fwPins = true,
		/* bcm2712-rpi-5-b.dts and the UEFI v0.3 sources agree. */
		.gioBase = 0x107d508500ull,
		.gioWlOnPin = 28,
	},
	{
		.id = RPI_BOARD_CM5,
		.wlOnSocPin = -1,
		.sdiobOnly = true,
	},
	{
		.id = RPI_BOARD_PI500,
		.wlOnSocPin = -1,
		.sdiobOnly = true,
	},
	{
		.id = RPI_BOARD_PI4,
		.freeCardPins = true,
		.sharedIrq = true,
		.wlOnSocPin = -1,
		.cardIntrOn = true,
	},
	{
		/*
		 * Any board not listed: the hardware of the Pi 4 entry, no
		 * tuning default.
		 */
		.id = RPI_BOARD_UNKNOWN,
		.freeCardPins = true,
		.sharedIrq = true,
		.wlOnSocPin = -1,
	},
};

#define	NUM_BOARDS	(sizeof(cywfmBoards) / sizeof(cywfmBoards[0]))

/* Profile of the board with this device tree name; never NULL. */
const struct cywfmBoard *
cywfmBoardFind(const char *compatible)
{
	enum rpiBoard id = rpiBoardByCompatible(compatible);
	size_t i;

	for (i = 0; i < NUM_BOARDS - 1; i++)
		if (cywfmBoards[i].id == id)
			break;
	return (&cywfmBoards[i]);
}

/* Name for the log: the board's own, or the fallback's. */
const char *
cywfmBoardName(const struct cywfmBoard *board)
{

	if (board->id == RPI_BOARD_UNKNOWN)
		return ("unlisted board, Raspberry Pi 4 pins");
	return (rpiBoardName(board->id));
}

/*
 * Whether a switch is on: tunable 0 is off, -1 (CYWFM_TUNE_BOARD) is
 * what the board profile says, any other value is on.
 */
bool
cywfmBoardTune(int tunable, bool boardOn)
{

	if (tunable == CYWFM_TUNE_BOARD)
		return (boardOn);
	return (tunable != 0);
}

/*
 * Device tree name of the board with this SMBIOS product name, for
 * machines started without a device tree; NULL when none is listed.
 */
const char *
cywfmBoardByProduct(const char *product)
{

	return (rpiBoardCompatible(rpiBoardByProduct(product)));
}

/* The board's own firmware choice for this chip, or NULL: chip table. */
const struct cywfmBoardFw *
cywfmBoardFwFind(const struct cywfmBoard *board, uint16_t chipId,
    uint8_t rev)
{
	size_t i;

	if (rev > MAX_REV)
		return (NULL);
	for (i = 0; i < board->numFw; i++)
		if (board->fw[i].chipId == chipId &&
		    (board->fw[i].revMask & (1u << rev)) != 0)
			return (&board->fw[i]);
	return (NULL);
}
