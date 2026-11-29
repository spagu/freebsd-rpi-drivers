/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* Host tests for driver/rp1fan_hw.c: the register blocks are arrays. */

#include <string.h>

#include "check.h"
#include "rp1fan_hw.h"
#include "rp1fan_reg.h"

#define	WORDS	(RP1FAN_BLOCK_SIZE / 4)

static uint32_t avs[WORDS], sys[WORDS], clk[WORDS], pwm[WORDS];
static uint32_t gpio[WORDS], pads[WORDS];
static const struct rp1fanHw hw = { avs, sys, clk, pwm, gpio, pads };

static void
clearBlocks(void)
{

	memset(avs, 0, sizeof(avs));
	memset(sys, 0, sizeof(sys));
	memset(clk, 0, sizeof(clk));
	memset(pwm, 0, sizeof(pwm));
	memset(gpio, 0, sizeof(gpio));
	memset(pads, 0, sizeof(pads));
}

static void
testReads(void)
{

	clearBlocks();
	sys[0] = RP1FAN_CHIP_ID;
	avs[0x200 / 4] = 0x102db;
	pwm[0x3c / 4] = 3313;
	CHECK(rp1fanHwChipId(&hw) == 0x20001927);
	CHECK(rp1fanHwRawTemp(&hw) == 0x102db);
	CHECK(rp1fanHwRpm(&hw) == 3313);
}

static void
testStart(void)
{

	clearBlocks();
	/* The state a board was seen in before: function 5, other bits set. */
	gpio[0x5c / 4] = 0x85;
	pads[0x30 / 4] = 0x96;
	pwm[0x44 / 4] = 0xffffffff;
	pwm[0x00 / 4] = 0x1;

	rp1fanHwStart(&hw, 75);

	CHECK(clk[0x84 / 4] == 0x840);
	CHECK(clk[0x88 / 4] == 8);
	CHECK(clk[0x8c / 4] == 0x23550000);
	CHECK(gpio[0x5c / 4] == 0x80);		/* function 0, rest kept */
	CHECK(pads[0x30 / 4] == 0x16);		/* output enabled, rest kept */
	CHECK(pwm[0x44 / 4] == 0xffffff09);	/* mode, inverted, rest kept */
	CHECK(pwm[0x48 / 4] == 255);
	CHECK(pwm[0x50 / 4] == 75);
	CHECK(pwm[0x00 / 4] == 0x80000009);	/* channel 3, update, rest kept */
}

/* Start with the clock registers preset; true if they were rewritten. */
static int
clockRewritten(uint32_t ctrl, uint32_t divInt, uint32_t divFrac)
{

	clearBlocks();
	clk[0x84 / 4] = ctrl;
	clk[0x88 / 4] = divInt;
	clk[0x8c / 4] = divFrac;
	rp1fanHwStart(&hw, 0);
	CHECK(clk[0x84 / 4] == 0x840);
	CHECK(clk[0x88 / 4] == 8);
	CHECK(clk[0x8c / 4] == 0x23550000);
	return (clk[0x84 / 4] != ctrl || clk[0x88 / 4] != divInt ||
	    clk[0x8c / 4] != divFrac);
}

static void
testClock(void)
{

	CHECK(!clockRewritten(0x840, 8, 0x23550000));
	CHECK(clockRewritten(0x040, 8, 0x23550000));
	CHECK(clockRewritten(0x840, 9, 0x23550000));
	CHECK(clockRewritten(0x840, 8, 0));
}

static void
testSpeed(void)
{

	clearBlocks();
	rp1fanHwSetSpeed(&hw, 0);
	CHECK(pwm[0x50 / 4] == 0);
	CHECK(pwm[0x00 / 4] == 0x80000008);

	rp1fanHwSetSpeed(&hw, 255);
	CHECK(pwm[0x50 / 4] == 255);

	rp1fanHwSetSpeed(&hw, 256);
	CHECK(pwm[0x50 / 4] == 255);
}

int
main(void)
{

	testReads();
	testStart();
	testClock();
	testSpeed();
	return (CHECK_DONE("test_hw"));
}
