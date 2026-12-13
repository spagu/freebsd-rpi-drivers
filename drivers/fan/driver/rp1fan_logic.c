/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * Kernel-independent logic of the fan controller.  See rp1fan_logic.h.
 */

#ifdef _KERNEL
#include <sys/param.h>
#include <sys/systm.h>
#else
#include <string.h>
#endif

#include "rp1fan_logic.h"
#include "rp1fan_reg.h"

void
rp1fanDefaults(struct rp1fanConfig *cfg)
{
	static const struct rp1fanConfig defaults = {
		.trip = { 50000, 60000, 67500, 75000 },
		.speed = { 75, 125, 175, 250 },
		.hyst = { 5000, 5000, 5000, 5000 },
	};

	*cfg = defaults;
}

void
rp1fanSetHyst(struct rp1fanConfig *cfg, uint32_t hyst)
{
	uint32_t i;

	for (i = 0; i < RP1FAN_LEVELS; i++)
		cfg->hyst[i] = hyst;
}

bool
rp1fanBoardKnown(const char *product)
{

	if (product == NULL)
		return (false);
	return (strcmp(product, "Raspberry Pi 5 Model B") == 0);
}

bool
rp1fanTempFromRaw(uint32_t raw, int32_t *milliC)
{
	int32_t temp;

	if ((raw & RP1FAN_TEMP_VALID) == 0)
		return (false);
	temp = RP1FAN_TEMP_OFFSET -
	    RP1FAN_TEMP_SLOPE * (int32_t)(raw & RP1FAN_TEMP_CODE);
	if (temp < RP1FAN_TEMP_MIN || temp > RP1FAN_TEMP_MAX)
		return (false);
	*milliC = temp;
	return (true);
}

uint32_t
rp1fanNextState(const struct rp1fanConfig *cfg, uint32_t state, int32_t milliC)
{
	uint32_t level;
	int32_t trip;

	/* The highest level wins, so the trips need not be in order. */
	for (level = RP1FAN_LEVELS; level >= 1; level--) {
		trip = (int32_t)cfg->trip[level - 1];
		if (milliC >= trip)
			return (level);
		if (state >= level &&
		    milliC >= trip - (int32_t)cfg->hyst[level - 1])
			return (level);
	}
	return (0);
}

uint32_t
rp1fanSpeed(const struct rp1fanConfig *cfg, uint32_t state, bool sensorOk,
    int manual)
{

	if (manual >= 0 && manual <= RP1FAN_SPEED_MAX)
		return ((uint32_t)manual);
	if (!sensorOk || state > RP1FAN_LEVELS)
		return (RP1FAN_SPEED_MAX);
	if (state == 0)
		return (0);
	return (cfg->speed[state - 1]);
}
