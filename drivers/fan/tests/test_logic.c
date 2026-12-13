/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* Host tests for driver/rp1fan_logic.c. */

#include "check.h"
#include "rp1fan_logic.h"
#include "rp1fan_reg.h"

/* The sensor register for a temperature code with the valid bit set. */
static uint32_t
rawFor(uint32_t code)
{

	return (RP1FAN_TEMP_VALID | code);
}

static void
testBoard(void)
{

	CHECK(rp1fanBoardKnown("Raspberry Pi 5 Model B"));
	CHECK(!rp1fanBoardKnown("Raspberry Pi 4 Model B"));
	CHECK(!rp1fanBoardKnown(""));
	CHECK(!rp1fanBoardKnown(NULL));
}

static void
testTemp(void)
{
	int32_t milliC = 12345;

	/* Without the valid bit the value is not touched. */
	CHECK(!rp1fanTempFromRaw(731, &milliC));
	CHECK(milliC == 12345);

	/* 450000 - 550 * 731 = 47950: the 47.9 C of an idle board. */
	CHECK(rp1fanTempFromRaw(rawFor(731), &milliC));
	CHECK(milliC == 47950);

	/* Bits above the code and beside the valid bit do not count. */
	CHECK(rp1fanTempFromRaw(rawFor(731) | 0x400, &milliC));
	CHECK(milliC == 47950);

	/* The ends of the accepted range: 150000 and -40000 exactly. */
	CHECK(!rp1fanTempFromRaw(rawFor(545), &milliC));	/* 150250 */
	CHECK(rp1fanTempFromRaw(rawFor(546), &milliC));
	CHECK(milliC == 149700);
	CHECK(rp1fanTempFromRaw(rawFor(890), &milliC));
	CHECK(milliC == -39500);
	CHECK(!rp1fanTempFromRaw(rawFor(891), &milliC));	/* -40050 */
	CHECK(milliC == -39500);
}

static void
testState(void)
{
	struct rp1fanConfig cfg;

	rp1fanDefaults(&cfg);
	CHECK(cfg.trip[0] == 50000 && cfg.trip[3] == 75000);
	CHECK(cfg.speed[0] == 75 && cfg.speed[3] == 250);
	CHECK(cfg.hyst[0] == 5000 && cfg.hyst[1] == 5000);
	CHECK(cfg.hyst[2] == 5000 && cfg.hyst[3] == 5000);

	/* Rising: a level starts exactly at its trip. */
	CHECK(rp1fanNextState(&cfg, 0, 49999) == 0);
	CHECK(rp1fanNextState(&cfg, 0, 50000) == 1);
	CHECK(rp1fanNextState(&cfg, 1, 59999) == 1);
	CHECK(rp1fanNextState(&cfg, 1, 60000) == 2);
	CHECK(rp1fanNextState(&cfg, 2, 67500) == 3);
	CHECK(rp1fanNextState(&cfg, 0, 75000) == 4);
	CHECK(rp1fanNextState(&cfg, 0, 110000) == 4);

	/* Falling: a level is kept until hyst below its trip. */
	CHECK(rp1fanNextState(&cfg, 1, 45000) == 1);
	CHECK(rp1fanNextState(&cfg, 1, 44999) == 0);
	CHECK(rp1fanNextState(&cfg, 4, 70000) == 4);
	CHECK(rp1fanNextState(&cfg, 4, 69999) == 3);
	CHECK(rp1fanNextState(&cfg, 4, 20000) == 0);

	/* Hysteresis belongs to the level held, not to the ones above. */
	CHECK(rp1fanNextState(&cfg, 0, 47000) == 0);
	CHECK(rp1fanNextState(&cfg, 2, 66000) == 2);

	/* Below zero, and a hysteresis larger than the trip. */
	cfg.trip[0] = 1000;
	cfg.hyst[0] = 5000;
	CHECK(rp1fanNextState(&cfg, 0, -3000) == 0);
	CHECK(rp1fanNextState(&cfg, 1, -3000) == 1);
	CHECK(rp1fanNextState(&cfg, 1, -4001) == 0);

	/* Trips out of order: the highest level that applies wins. */
	rp1fanDefaults(&cfg);
	cfg.trip[3] = 40000;
	CHECK(rp1fanNextState(&cfg, 0, 41000) == 4);
}

static void
testHyst(void)
{
	struct rp1fanConfig cfg;

	/* One value for every level, and nothing else changes. */
	rp1fanDefaults(&cfg);
	rp1fanSetHyst(&cfg, 3000);
	CHECK(cfg.hyst[0] == 3000 && cfg.hyst[1] == 3000);
	CHECK(cfg.hyst[2] == 3000 && cfg.hyst[3] == 3000);
	CHECK(cfg.trip[0] == 50000 && cfg.trip[3] == 75000);
	CHECK(cfg.speed[0] == 75 && cfg.speed[3] == 250);

	/* Wide at the bottom, narrow at the top. */
	cfg.hyst[0] = 8000;
	cfg.hyst[1] = 4000;
	cfg.hyst[2] = 1000;
	cfg.hyst[3] = 0;
	CHECK(rp1fanNextState(&cfg, 4, 75000) == 4);
	CHECK(rp1fanNextState(&cfg, 4, 74999) == 3);
	CHECK(rp1fanNextState(&cfg, 3, 66500) == 3);
	CHECK(rp1fanNextState(&cfg, 3, 66499) == 2);
	CHECK(rp1fanNextState(&cfg, 2, 56000) == 2);
	CHECK(rp1fanNextState(&cfg, 2, 55999) == 1);
	CHECK(rp1fanNextState(&cfg, 1, 42000) == 1);
	CHECK(rp1fanNextState(&cfg, 1, 41999) == 0);

	/* Rising is not affected. */
	CHECK(rp1fanNextState(&cfg, 0, 49999) == 0);
	CHECK(rp1fanNextState(&cfg, 3, 74999) == 3);

	/* A band that reaches below the trips of the levels under it. */
	cfg.hyst[3] = 20000;
	CHECK(rp1fanNextState(&cfg, 4, 55000) == 4);
	CHECK(rp1fanNextState(&cfg, 3, 55000) == 1);

	/* Left, it falls to the level whose own band still holds. */
	CHECK(rp1fanNextState(&cfg, 4, 54999) == 1);
	cfg.hyst[2] = 15000;
	CHECK(rp1fanNextState(&cfg, 4, 54999) == 3);
}

static void
testSpeed(void)
{
	struct rp1fanConfig cfg;

	rp1fanDefaults(&cfg);

	/* Following the sensor. */
	CHECK(rp1fanSpeed(&cfg, 0, true, RP1FAN_MANUAL_AUTO) == 0);
	CHECK(rp1fanSpeed(&cfg, 1, true, RP1FAN_MANUAL_AUTO) == 75);
	CHECK(rp1fanSpeed(&cfg, 2, true, RP1FAN_MANUAL_AUTO) == 125);
	CHECK(rp1fanSpeed(&cfg, 3, true, RP1FAN_MANUAL_AUTO) == 175);
	CHECK(rp1fanSpeed(&cfg, 4, true, RP1FAN_MANUAL_AUTO) == 250);

	/* No reading, or a level that does not exist: full speed. */
	CHECK(rp1fanSpeed(&cfg, 0, false, RP1FAN_MANUAL_AUTO) == 255);
	CHECK(rp1fanSpeed(&cfg, 5, true, RP1FAN_MANUAL_AUTO) == 255);

	/* A manual speed wins over both; values outside 0-255 do not. */
	CHECK(rp1fanSpeed(&cfg, 4, true, 0) == 0);
	CHECK(rp1fanSpeed(&cfg, 0, false, 40) == 40);
	CHECK(rp1fanSpeed(&cfg, 0, true, 255) == 255);
	CHECK(rp1fanSpeed(&cfg, 1, true, 256) == 75);
	CHECK(rp1fanSpeed(&cfg, 1, true, -2) == 75);
}

int
main(void)
{

	testBoard();
	testTemp();
	testState();
	testHyst();
	testSpeed();
	return (CHECK_DONE("test_logic"));
}
