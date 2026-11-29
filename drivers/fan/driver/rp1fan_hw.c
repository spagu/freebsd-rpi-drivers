/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * Register sequences of the fan.  See rp1fan_hw.h.
 */

#include "rp1fan_hw.h"
#include "rp1fan_reg.h"

static uint32_t
rp1fanRead(volatile uint32_t *block, uint32_t offset)
{

	return (block[offset / 4]);
}

static void
rp1fanWrite(volatile uint32_t *block, uint32_t offset, uint32_t value)
{

	block[offset / 4] = value;
}

/*
 * The PWM1 clock is off after reset, and a PWM without a clock accepts
 * writes and does nothing.  A clock that already runs as wanted is left
 * alone, so that a reload does not disturb the fan.
 */
static void
rp1fanClockStart(const struct rp1fanHw *hw)
{
	const uint32_t running = RP1FAN_CLK_SOURCE | RP1FAN_CLK_ENABLE;

	if (rp1fanRead(hw->clk, RP1FAN_CLK_PWM1_CTRL) == running &&
	    rp1fanRead(hw->clk, RP1FAN_CLK_PWM1_DIV_INT) ==
	    RP1FAN_CLK_DIV_INT &&
	    rp1fanRead(hw->clk, RP1FAN_CLK_PWM1_DIV_FRAC) ==
	    RP1FAN_CLK_DIV_FRAC)
		return;

	/* Source first with the clock stopped, then dividers, then enable. */
	rp1fanWrite(hw->clk, RP1FAN_CLK_PWM1_CTRL, RP1FAN_CLK_SOURCE);
	rp1fanWrite(hw->clk, RP1FAN_CLK_PWM1_DIV_INT, RP1FAN_CLK_DIV_INT);
	rp1fanWrite(hw->clk, RP1FAN_CLK_PWM1_DIV_FRAC, RP1FAN_CLK_DIV_FRAC);
	rp1fanWrite(hw->clk, RP1FAN_CLK_PWM1_CTRL, running);
}

/* Give GPIO45 to PWM1 and let its pad drive the line. */
static void
rp1fanPinStart(const struct rp1fanHw *hw)
{
	uint32_t value;

	value = rp1fanRead(hw->gpio, RP1FAN_GPIO_CTRL);
	rp1fanWrite(hw->gpio, RP1FAN_GPIO_CTRL,
	    value & ~RP1FAN_GPIO_FUNC_MASK);

	value = rp1fanRead(hw->pads, RP1FAN_PAD);
	rp1fanWrite(hw->pads, RP1FAN_PAD, value & ~RP1FAN_PAD_OUT_DISABLE);
}

uint32_t
rp1fanHwChipId(const struct rp1fanHw *hw)
{

	return (rp1fanRead(hw->sys, RP1FAN_SYS_CHIP_ID));
}

void
rp1fanHwStart(const struct rp1fanHw *hw, uint32_t speed)
{
	uint32_t value;

	rp1fanClockStart(hw);
	rp1fanPinStart(hw);

	value = rp1fanRead(hw->pwm, RP1FAN_PWM_CHAN_CTRL);
	value &= ~RP1FAN_PWM_CHAN_MASK;
	value |= RP1FAN_PWM_CHAN_MODE | RP1FAN_PWM_CHAN_INVERT;
	rp1fanWrite(hw->pwm, RP1FAN_PWM_CHAN_CTRL, value);
	rp1fanWrite(hw->pwm, RP1FAN_PWM_RANGE, RP1FAN_PWM_TICKS);

	rp1fanHwSetSpeed(hw, speed);
}

void
rp1fanHwSetSpeed(const struct rp1fanHw *hw, uint32_t speed)
{
	uint32_t value;

	if (speed > RP1FAN_PWM_TICKS)
		speed = RP1FAN_PWM_TICKS;
	rp1fanWrite(hw->pwm, RP1FAN_PWM_DUTY, speed);

	/* The new duty takes effect when the update bit is written. */
	value = rp1fanRead(hw->pwm, RP1FAN_PWM_GLOBAL_CTRL);
	rp1fanWrite(hw->pwm, RP1FAN_PWM_GLOBAL_CTRL,
	    value | RP1FAN_PWM_ENABLE | RP1FAN_PWM_UPDATE);
}

uint32_t
rp1fanHwRawTemp(const struct rp1fanHw *hw)
{

	return (rp1fanRead(hw->avs, RP1FAN_AVS_TEMP));
}

uint32_t
rp1fanHwRpm(const struct rp1fanHw *hw)
{

	return (rp1fanRead(hw->pwm, RP1FAN_PWM_RPM));
}
