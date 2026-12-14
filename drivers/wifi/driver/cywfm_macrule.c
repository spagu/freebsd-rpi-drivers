/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* The choice of the station address.  See cywfm_macrule.h. */

#ifndef _KERNEL
#include <string.h>
#else
#include <sys/param.h>
#include <sys/systm.h>
#endif

#include "cywfm_macrule.h"

#define	FNV64_OFFSET	0xcbf29ce484222325ULL
#define	FNV64_PRIME	0x100000001b3ULL
#define	MAC_LOCAL	0x02	/* locally administered */
#define	MAC_GROUP	0x01	/* multicast */

static int
hexValue(char c)
{

	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	return (-1);
}

static bool
macUsable(const uint8_t mac[CYWFM_MACRULE_LEN])
{
	uint8_t any;
	int i;

	for (any = 0, i = 0; i < CYWFM_MACRULE_LEN; i++)
		any |= mac[i];
	return (any != 0 && (mac[0] & MAC_GROUP) == 0);
}

/* Six hex pairs with ':' between them, ending at text + len. */
static bool
macParseLen(const char *text, size_t len, uint8_t mac[CYWFM_MACRULE_LEN])
{
	int hi, lo, i;

	if (len != 3 * CYWFM_MACRULE_LEN - 1)
		return (false);
	for (i = 0; i < CYWFM_MACRULE_LEN; i++) {
		hi = hexValue(text[3 * i]);
		lo = hexValue(text[3 * i + 1]);
		if (hi < 0 || lo < 0)
			return (false);
		if (i < CYWFM_MACRULE_LEN - 1 && text[3 * i + 2] != ':')
			return (false);
		mac[i] = (uint8_t)(hi << 4 | lo);
	}
	return (macUsable(mac));
}

bool
cywfmMacParse(const char *text, uint8_t mac[CYWFM_MACRULE_LEN])
{

	return (macParseLen(text, strlen(text), mac));
}

bool
cywfmMacNvramDefault(const uint8_t *nvram, size_t len,
    uint8_t mac[CYWFM_MACRULE_LEN])
{
	const size_t keyLen = sizeof(CYWFM_MACRULE_KEY) - 1;
	size_t pos, end;

	for (pos = 0; pos < len; pos = end + 1) {
		for (end = pos; end < len && nvram[end] != '\0'; end++)
			;
		if (end - pos > keyLen &&
		    memcmp(nvram + pos, CYWFM_MACRULE_KEY, keyLen) == 0)
			return (macParseLen((const char *)nvram + pos + keyLen,
			    end - pos - keyLen, mac));
	}
	return (false);
}

bool
cywfmMacFromId(const char *id, uint8_t mac[CYWFM_MACRULE_LEN])
{
	uint64_t hash;
	int i;

	if (id[0] == '\0')
		return (false);
	for (hash = FNV64_OFFSET; *id != '\0'; id++)
		hash = (hash ^ (uint8_t)*id) * FNV64_PRIME;
	/* Fold the top 16 bits in, then take six bytes. */
	hash ^= hash >> 48;
	for (i = 0; i < CYWFM_MACRULE_LEN; i++)
		mac[i] = (uint8_t)(hash >> (8 * (CYWFM_MACRULE_LEN - 1 - i)));
	mac[0] = (uint8_t)((mac[0] | MAC_LOCAL) & ~MAC_GROUP);
	return (true);
}

enum cywfmMacSource
cywfmMacPick(const struct cywfmMacInput *in, uint8_t out[CYWFM_MACRULE_LEN],
    bool *badTunable)
{
	uint8_t def[CYWFM_MACRULE_LEN];

	*badTunable = false;
	if (in->tunable != NULL && in->tunable[0] != '\0') {
		if (cywfmMacParse(in->tunable, out))
			return (CYWFM_MAC_TUNABLE);
		*badTunable = true;
	}
	memcpy(out, in->fwMac, CYWFM_MACRULE_LEN);
	if (in->nvram == NULL ||
	    !cywfmMacNvramDefault(in->nvram, in->nvramLen, def) ||
	    memcmp(in->fwMac, def, CYWFM_MACRULE_LEN) != 0)
		return (CYWFM_MAC_CHIP);
	if (in->boardMac && in->boardId != NULL &&
	    cywfmMacFromId(in->boardId, out))
		return (CYWFM_MAC_BOARD);
	return (CYWFM_MAC_NVRAM);
}

const char *
cywfmMacSourceName(enum cywfmMacSource source)
{

	switch (source) {
	case CYWFM_MAC_TUNABLE:
		return ("tunable");
	case CYWFM_MAC_BOARD:
		return ("board");
	case CYWFM_MAC_NVRAM:
		return ("nvram");
	default:
		return ("chip");
	}
}
