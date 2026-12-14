/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * cywfm: which station address the module uses, decided without the
 * kernel so that it can be tested on the host (tests/test_macrule.c).
 *
 * Every NVRAM file of a chip carries the same "macaddr=" line.  A chip
 * that finds no address of its own reports that default, and two such
 * boards on one network take each other's place (docs/mac-address.md).
 * The rule, in order:
 *
 *   tunable   hw.cywfm.macaddr holds a usable address: that one
 *   chip      the firmware reports an address other than the NVRAM
 *             default: the chip's own, left alone
 *   board     the firmware reports the default and the board has an
 *             identity (serial number): an address derived from it,
 *             locally administered, the same at every load
 *   nvram     nothing else is known, or hw.cywfm.board_mac=0: the
 *             default stays
 *
 * cywfm_macaddr.c reads the identity and writes the address.
 */

#ifndef _CYWFM_MACRULE_H_
#define	_CYWFM_MACRULE_H_

#ifdef _KERNEL
#include <sys/param.h>
#include <sys/systm.h>
#else
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#endif

#define	CYWFM_MACRULE_LEN	6
#define	CYWFM_MACRULE_KEY	"macaddr="

enum cywfmMacSource {
	CYWFM_MAC_CHIP = 0,
	CYWFM_MAC_TUNABLE,
	CYWFM_MAC_BOARD,
	CYWFM_MAC_NVRAM
};

struct cywfmMacInput {
	const uint8_t	*fwMac;		/* "cur_etheraddr" of the firmware */
	const uint8_t	*nvram;		/* packed NVRAM, may be NULL */
	size_t		nvramLen;
	const char	*tunable;	/* hw.cywfm.macaddr, may be NULL */
	const char	*boardId;	/* serial number, may be NULL */
	bool		boardMac;	/* hw.cywfm.board_mac */
};

/* "aa:bb:cc:dd:ee:ff": six hex pairs, unicast, not all zero. */
bool	cywfmMacParse(const char *text, uint8_t mac[CYWFM_MACRULE_LEN]);
/* The "macaddr=" entry of a packed NVRAM (NUL-separated entries). */
bool	cywfmMacNvramDefault(const uint8_t *nvram, size_t len,
	    uint8_t mac[CYWFM_MACRULE_LEN]);
/* A locally administered unicast address from an identity string. */
bool	cywfmMacFromId(const char *id, uint8_t mac[CYWFM_MACRULE_LEN]);
/*
 * Apply the rule.  out gets the address to use; *badTunable is set
 * when hw.cywfm.macaddr is set and not usable.
 */
enum cywfmMacSource cywfmMacPick(const struct cywfmMacInput *in,
	    uint8_t out[CYWFM_MACRULE_LEN], bool *badTunable);
const char *cywfmMacSourceName(enum cywfmMacSource source);

#endif /* _CYWFM_MACRULE_H_ */
