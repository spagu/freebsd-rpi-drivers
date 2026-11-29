/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * Register sequences of the fan.  The functions work on mapped register
 * blocks and know nothing about how they were mapped, so the host tests
 * run them on plain arrays (tests/test_hw.c).  The kernel maps the
 * blocks in rp1fan_map.c.
 */

#ifndef _RP1FAN_HW_H_
#define	_RP1FAN_HW_H_

#ifdef _KERNEL
#include <sys/types.h>
#else
#include <stdint.h>
#endif

/* One pointer per block of RP1FAN_BLOCK_SIZE bytes (rp1fan_reg.h). */
struct rp1fanHw {
	volatile uint32_t	*avs;	/* SoC temperature sensor */
	volatile uint32_t	*sys;	/* RP1 system information */
	volatile uint32_t	*clk;	/* RP1 clocks */
	volatile uint32_t	*pwm;	/* RP1 PWM1 */
	volatile uint32_t	*gpio;	/* RP1 pin control, bank 2 */
	volatile uint32_t	*pads;	/* RP1 pads, bank 2 */
};

/* The chip identifier; RP1FAN_CHIP_ID on an RP1. */
uint32_t	rp1fanHwChipId(const struct rp1fanHw *hw);

/*
 * Turn on the PWM clock, hand pin GPIO45 to the PWM, set up the fan's
 * channel and run it at `speed`.
 */
void		rp1fanHwStart(const struct rp1fanHw *hw, uint32_t speed);

/* Speed 0 (stopped) to 255 (full); larger values count as 255. */
void		rp1fanHwSetSpeed(const struct rp1fanHw *hw, uint32_t speed);

/* The sensor register, for rp1fanTempFromRaw(). */
uint32_t	rp1fanHwRawTemp(const struct rp1fanHw *hw);

/* Revolutions per minute as the RP1 firmware reports them. */
uint32_t	rp1fanHwRpm(const struct rp1fanHw *hw);

#endif /* _RP1FAN_HW_H_ */
