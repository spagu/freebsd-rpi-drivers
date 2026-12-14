/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* Host-side tests for driver/cywfm_macrule.c. */

#include <stdio.h>
#include <string.h>

#include "cywfm_macrule.h"

static int failures;

#define	CHECK(cond) do {						\
	if (!(cond)) {							\
		printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);	\
		failures++;						\
	}								\
} while (0)

/* A packed NVRAM: entries, each ended by a NUL. */
static const uint8_t nvram[] =
    "boardtype=0x06e4\0macaddr=b8:27:eb:74:f2:6c\0il0macaddr=00:90:4c:c5:12:38";
static const uint8_t nvDefault[] = { 0xb8, 0x27, 0xeb, 0x74, 0xf2, 0x6c };
static const uint8_t chipOwn[] = { 0xdc, 0xa6, 0x32, 0x01, 0x02, 0x03 };

static void
testParse(void)
{
	static const char *const bad[] = { "", "b8:27:eb:74:f2", "b8:27:eb:74:f2:6c:",
	    "b8:27:eb:74:f2:6g", "b8:27:eb:74:f2:g6", "b8-27-eb-74-f2-6c",
	    "b827eb74f26c00000", "00:00:00:00:00:00", "01:00:5e:00:00:01",
	    "ff:ff:ff:ff:ff:ff", " 8:27:eb:74:f2:6c", "b8:27:eb:74:f2:/c",
	    "b8:27:eb:74:f2:6@", "b8:27:eb:74:f2:6`" };
	uint8_t mac[CYWFM_MACRULE_LEN];
	size_t i;

	CHECK(cywfmMacParse("b8:27:eb:74:f2:6c", mac));
	CHECK(memcmp(mac, nvDefault, sizeof(mac)) == 0);
	CHECK(cywfmMacParse("DC:A6:32:01:02:03", mac));
	CHECK(memcmp(mac, chipOwn, sizeof(mac)) == 0);
	CHECK(cywfmMacParse("0a:9F:af:AF:09:90", mac));
	CHECK(mac[1] == 0x9f && mac[2] == 0xaf && mac[3] == 0xaf);
	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		CHECK(!cywfmMacParse(bad[i], mac));
}

static void
testNvram(void)
{
	static const uint8_t none[] = "boardtype=0x06e4\0il0macaddr=00:90:4c:c5:12:38";
	static const uint8_t broken[] = "macaddr=b8:27:eb\0macaddr=b8:27:eb:74:f2:6c";
	static const uint8_t empty[] = "macaddr=\0x=1";
	uint8_t mac[CYWFM_MACRULE_LEN];

	CHECK(cywfmMacNvramDefault(nvram, sizeof(nvram), mac));
	CHECK(memcmp(mac, nvDefault, sizeof(mac)) == 0);
	/* Without the list's closing NUL the last entry still ends. */
	CHECK(cywfmMacNvramDefault(nvram + 17, 25, mac));
	CHECK(!cywfmMacNvramDefault(none, sizeof(none), mac));
	/* The first macaddr entry decides. */
	CHECK(!cywfmMacNvramDefault(broken, sizeof(broken), mac));
	CHECK(!cywfmMacNvramDefault(empty, sizeof(empty), mac));
	CHECK(!cywfmMacNvramDefault(nvram, 0, mac));
}

static void
testFromId(void)
{
	uint8_t a[CYWFM_MACRULE_LEN], b[CYWFM_MACRULE_LEN];
	char id[20];
	int i;

	CHECK(!cywfmMacFromId("", a));
	CHECK(cywfmMacFromId("10000000abcdef01", a));
	CHECK(cywfmMacFromId("10000000abcdef01", b));
	CHECK(memcmp(a, b, sizeof(a)) == 0);
	CHECK(cywfmMacFromId("10000000abcdef02", b));
	CHECK(memcmp(a, b, sizeof(a)) != 0);
	/* Always locally administered and unicast. */
	for (i = 0; i < 256; i++) {
		snprintf(id, sizeof(id), "serial-%d", i);
		CHECK(cywfmMacFromId(id, a));
		CHECK((a[0] & 0x03) == 0x02);
	}
}

static void
testPick(void)
{
	struct cywfmMacInput in;
	uint8_t out[CYWFM_MACRULE_LEN], want[CYWFM_MACRULE_LEN];
	bool bad;

	in.fwMac = nvDefault;
	in.nvram = nvram;
	in.nvramLen = sizeof(nvram);
	in.tunable = "";
	in.boardId = "10000000abcdef01";
	in.boardMac = true;

	/* The default with a serial number: the board's address. */
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_BOARD && !bad);
	CHECK(cywfmMacFromId(in.boardId, want));
	CHECK(memcmp(out, want, sizeof(out)) == 0);

	/* The chip's own address is left alone. */
	in.fwMac = chipOwn;
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_CHIP && !bad);
	CHECK(memcmp(out, chipOwn, sizeof(out)) == 0);

	/* The tunable wins over both. */
	in.tunable = "02:11:22:33:44:55";
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_TUNABLE && !bad);
	CHECK(out[0] == 0x02 && out[5] == 0x55);
	in.fwMac = nvDefault;
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_TUNABLE && !bad);

	/* A bad tunable is reported and the rule goes on. */
	in.tunable = "01:11:22:33:44:55";
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_BOARD && bad);
	in.tunable = NULL;
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_BOARD && !bad);

	/* The default stays: switched off, or no identity. */
	in.boardMac = false;
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_NVRAM);
	CHECK(memcmp(out, nvDefault, sizeof(out)) == 0);
	in.boardMac = true;
	in.boardId = NULL;
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_NVRAM);
	in.boardId = "";
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_NVRAM);
	CHECK(memcmp(out, nvDefault, sizeof(out)) == 0);

	/* No default known: what the firmware reports is taken as its own. */
	in.boardId = "10000000abcdef01";
	in.nvram = NULL;
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_CHIP);
	in.nvram = (const uint8_t *)"x=1";
	in.nvramLen = 4;
	CHECK(cywfmMacPick(&in, out, &bad) == CYWFM_MAC_CHIP);
	CHECK(memcmp(out, nvDefault, sizeof(out)) == 0);
}

int
main(void)
{

	testParse();
	testNvram();
	testFromId();
	testPick();
	CHECK(strcmp(cywfmMacSourceName(CYWFM_MAC_CHIP), "chip") == 0);
	CHECK(strcmp(cywfmMacSourceName(CYWFM_MAC_TUNABLE), "tunable") == 0);
	CHECK(strcmp(cywfmMacSourceName(CYWFM_MAC_BOARD), "board") == 0);
	CHECK(strcmp(cywfmMacSourceName(CYWFM_MAC_NVRAM), "nvram") == 0);
	if (failures == 0)
		printf("test_macrule: all passed\n");
	return (failures != 0);
}
