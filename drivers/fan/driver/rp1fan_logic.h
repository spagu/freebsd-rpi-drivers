/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * The parts of the fan controller that need no kernel: which board this
 * is, what the sensor register means, which level a temperature belongs
 * to and which speed a level runs at.  Built into the module and into
 * the host tests (tests/test_logic.c).
 */

#ifndef _RP1FAN_LOGIC_H_
#define	_RP1FAN_LOGIC_H_

#ifdef _KERNEL
#include <sys/types.h>
#else
#include <stdbool.h>
#include <stdint.h>
#endif

#define	RP1FAN_LEVELS		4	/* thresholds; level 0 is "stopped" */
#define	RP1FAN_SPEED_MAX	255
#define	RP1FAN_TRIP_MAX		120000	/* milli-degrees C */
#define	RP1FAN_HYST_MAX		20000	/* milli-degrees C */
#define	RP1FAN_MANUAL_AUTO	(-1)	/* hw.rp1fan.manual: follow the sensor */
#define	RP1FAN_TEMP_MIN		(-40000)
#define	RP1FAN_TEMP_MAX		150000

/*
 * trip[n] is the temperature from which level n + 1 applies, speed[n]
 * the speed of that level, hyst[n] how far below trip[n] that level is
 * left again.
 */
struct rp1fanConfig {
	uint32_t	trip[RP1FAN_LEVELS];	/* milli-degrees C */
	uint32_t	speed[RP1FAN_LEVELS];	/* 0-255 */
	uint32_t	hyst[RP1FAN_LEVELS];	/* milli-degrees C */
};

/* The values the Raspberry Pi documentation gives for this fan. */
void		rp1fanDefaults(struct rp1fanConfig *cfg);

/* The same hysteresis for every level. */
void		rp1fanSetHyst(struct rp1fanConfig *cfg, uint32_t hyst);

/* True for the SMBIOS system product names the module knows. */
bool		rp1fanBoardKnown(const char *product);

/*
 * Sensor register to milli-degrees C.  False when the register carries
 * no valid reading or the result is outside TEMP_MIN..TEMP_MAX; milliC is
 * then left alone.
 */
bool		rp1fanTempFromRaw(uint32_t raw, int32_t *milliC);

/* The level (0..RP1FAN_LEVELS) for a temperature, coming from `state`. */
uint32_t	rp1fanNextState(const struct rp1fanConfig *cfg, uint32_t state,
		    int32_t milliC);

/*
 * The speed to run at.  A manual value of 0-255 wins; without a valid
 * sensor reading the fan runs at full speed.
 */
uint32_t	rp1fanSpeed(const struct rp1fanConfig *cfg, uint32_t state,
		    bool sensorOk, int manual);

#endif /* _RP1FAN_LOGIC_H_ */
