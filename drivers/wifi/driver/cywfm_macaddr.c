/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * cywfm: the station address (docs/mac-address.md).  The firmware's
 * "cur_etheraddr" is read first; cywfm_macrule.c decides whether it
 * stays.  A different address is written to "cur_etheraddr" here,
 * before the radio comes up, and read back.  A write the firmware
 * refuses leaves its address in use.
 *
 * The board's identity is the "serial-number" property of the device
 * tree root, or the SMBIOS system serial number (then the system UUID)
 * where the board started without a device tree.  It is never printed.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/bus.h>
#include <sys/kernel.h>
#include <sys/sysctl.h>

#include <dev/ofw/openfirm.h>

#include "cywfm_macrule.h"
#include "cywfm_var.h"

#define	CYWFM_MAC_VAR		"cur_etheraddr"
#define	CYWFM_BOARD_ID_LEN	64

static char	cywfmMacTunable[3 * CYWFM_MAC_LEN];
static int	cywfmBoardMac = 1;
static char	cywfmMacSource[8] = "chip";

SYSCTL_DECL(_hw_cywfm);
SYSCTL_STRING(_hw_cywfm, OID_AUTO, macaddr, CTLFLAG_RDTUN, cywfmMacTunable,
    sizeof(cywfmMacTunable), "Station address to use (aa:bb:cc:dd:ee:ff), "
    "empty: the chip's own or the board's");
SYSCTL_INT(_hw_cywfm, OID_AUTO, board_mac, CTLFLAG_RDTUN, &cywfmBoardMac, 0,
    "1: replace the NVRAM default address by one derived from the board's "
    "serial number, 0: keep what the firmware reports");
SYSCTL_STRING(_hw_cywfm, OID_AUTO, mac_source, CTLFLAG_RD, cywfmMacSource,
    sizeof(cywfmMacSource), "Where the station address came from: chip, "
    "tunable, board, nvram");

/* The first of the kernel environment variables that has a value. */
static void
cywfmBoardIdEnv(char *id, size_t size)
{
	static const char *const names[] = { "smbios.system.serial",
	    "smbios.system.uuid" };
	char *value;
	size_t i;

	for (i = 0; i < nitems(names) && id[0] == '\0'; i++) {
		value = kern_getenv(names[i]);
		if (value != NULL)
			strlcpy(id, value, size);
		freeenv(value);
	}
}

static void
cywfmBoardId(char *id, size_t size)
{
	phandle_t root;

	id[0] = '\0';
	root = OF_finddevice("/");
	if (root != -1 && OF_getprop(root, "serial-number", id, size) > 0)
		id[size - 1] = '\0';
	else
		id[0] = '\0';
	if (id[0] == '\0')
		cywfmBoardIdEnv(id, size);
}

/* Write mac to the firmware and check that it reads back. */
static int
cywfmMacWrite(struct cywfmSoftc *sc, const uint8_t mac[CYWFM_MAC_LEN])
{
	uint8_t got[CYWFM_MAC_LEN];
	size_t len;
	int error;

	error = cywfmVarSet(sc, CYWFM_MAC_VAR, mac, CYWFM_MAC_LEN);
	if (error != 0)
		return (error);
	error = cywfmVarGet(sc, CYWFM_MAC_VAR, got, sizeof(got), &len);
	if (error != 0)
		return (error);
	if (len < CYWFM_MAC_LEN || memcmp(got, mac, CYWFM_MAC_LEN) != 0)
		return (EIO);
	return (0);
}

/*
 * sc->mac holds what the firmware reported.  Replace it where the rule
 * says so.  Never fails the load.
 */
void
cywfmMacChoose(struct cywfmSoftc *sc)
{
	struct cywfmMacInput in;
	char id[CYWFM_BOARD_ID_LEN];
	uint8_t mac[CYWFM_MAC_LEN];
	enum cywfmMacSource source;
	bool badTunable;
	int error;

	cywfmBoardId(id, sizeof(id));
	in.fwMac = sc->mac;
	in.nvram = sc->nvram;
	in.nvramLen = sc->nvramLen;
	in.tunable = cywfmMacTunable;
	in.boardId = id;
	in.boardMac = cywfmBoardMac != 0;
	source = cywfmMacPick(&in, mac, &badTunable);
	if (badTunable)
		printf("cywfm: hw.cywfm.macaddr is not a unicast address "
		    "(aa:bb:cc:dd:ee:ff), ignored\n");
	if (source == CYWFM_MAC_NVRAM)
		printf("cywfm: the firmware reports the default address of "
		    "the NVRAM file%s; set hw.cywfm.macaddr\n",
		    cywfmBoardMac != 0 ? " and the board has no serial "
		    "number" : "");
	if (memcmp(mac, sc->mac, CYWFM_MAC_LEN) != 0) {
		error = cywfmMacWrite(sc, mac);
		if (error != 0) {
			printf("cywfm: station address %6D not taken by the "
			    "firmware (errno %d), it keeps %6D\n", mac, ":",
			    error, sc->mac, ":");
			source = CYWFM_MAC_CHIP;
		} else
			memcpy(sc->mac, mac, CYWFM_MAC_LEN);
	}
	strlcpy(cywfmMacSource, cywfmMacSourceName(source),
	    sizeof(cywfmMacSource));
}

/* hw.cywfm.mac_source, for the log line. */
const char *
cywfmMacSourceText(void)
{

	return (cywfmMacSource);
}
