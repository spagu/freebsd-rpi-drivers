/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * Addresses and register bits of the Raspberry Pi 5 fan: the temperature
 * sensor of the BCM2712 SoC and the PWM, clock, pin and pad registers of
 * the RP1 chip.  The numbers run the fan on the Pi 5 (tested 2026-12-13,
 * README.md); where each one comes from is [U]: the check is the RP1
 * peripherals datasheet and the temperature calibration in the SoC's
 * documentation, neither of which is in the repository.
 */

#ifndef _RP1FAN_REG_H_
#define	_RP1FAN_REG_H_

/* Physical addresses.  The RP1 one can be overridden (hw.rp1fan.rp1_base). */
#define	RP1FAN_AVS_BASE		0x107d542000UL	/* SoC AVS monitor */
#define	RP1FAN_RP1_BASE		0x1f00000000UL	/* RP1 peripherals */
#define	RP1FAN_BLOCK_SIZE	0x1000		/* one mapping per block */

/* Blocks inside RP1, as offsets from its base. */
#define	RP1FAN_SYS_OFF		0x00000		/* system information */
#define	RP1FAN_CLK_OFF		0x18000		/* clocks */
#define	RP1FAN_PWM_OFF		0x9c000		/* PWM1 */
#define	RP1FAN_GPIO_OFF		0xd8000		/* pin control, bank 2 */
#define	RP1FAN_PADS_OFF		0xf8000		/* pads, bank 2 */

/* System information block. */
#define	RP1FAN_SYS_CHIP_ID	0x00
#define	RP1FAN_CHIP_ID		0x20001927u

/* SoC temperature: milli-degrees C = OFFSET - SLOPE * code. */
#define	RP1FAN_AVS_TEMP		0x200
#define	RP1FAN_TEMP_VALID	(1u << 16)
#define	RP1FAN_TEMP_CODE	0x3ffu
#define	RP1FAN_TEMP_OFFSET	450000
#define	RP1FAN_TEMP_SLOPE	550

/*
 * PWM1 clock: the 50 MHz oscillator divided by 8.138 gives 6.144 MHz, so
 * a range of 255 ticks is about 24 kHz and a duty tick is one speed step.
 */
#define	RP1FAN_CLK_PWM1_CTRL	0x84
#define	RP1FAN_CLK_PWM1_DIV_INT	0x88
#define	RP1FAN_CLK_PWM1_DIV_FRAC 0x8c
#define	RP1FAN_CLK_SOURCE	0x00000040u	/* oscillator, not enabled */
#define	RP1FAN_CLK_ENABLE	0x00000800u
#define	RP1FAN_CLK_DIV_INT	8u
#define	RP1FAN_CLK_DIV_FRAC	0x23550000u

/* PWM1.  The fan is channel 3. */
#define	RP1FAN_PWM_CHANNEL	3
#define	RP1FAN_PWM_GLOBAL_CTRL	0x00
#define	RP1FAN_PWM_CHAN_CTRL	(0x14 + RP1FAN_PWM_CHANNEL * 0x10)
#define	RP1FAN_PWM_RANGE	(0x18 + RP1FAN_PWM_CHANNEL * 0x10)
#define	RP1FAN_PWM_DUTY		(0x20 + RP1FAN_PWM_CHANNEL * 0x10)
#define	RP1FAN_PWM_RPM		0x3c		/* written by the RP1 firmware */
#define	RP1FAN_PWM_CHAN_MASK	0x1ffu
#define	RP1FAN_PWM_CHAN_MODE	0x101u		/* trailing-edge mark-space */
#define	RP1FAN_PWM_CHAN_INVERT	(1u << 3)	/* duty 0 = fan stopped */
#define	RP1FAN_PWM_ENABLE	(1u << RP1FAN_PWM_CHANNEL)
#define	RP1FAN_PWM_UPDATE	(1u << 31)
#define	RP1FAN_PWM_TICKS	255u

/* Pin GPIO45 is entry 11 of bank 2 (pins 34-53). */
#define	RP1FAN_GPIO_CTRL	(11 * 8 + 4)
#define	RP1FAN_GPIO_FUNC_MASK	0x1fu		/* 0 = PWM1 */
#define	RP1FAN_PAD		(4 + 11 * 4)
#define	RP1FAN_PAD_OUT_DISABLE	(1u << 7)

#endif /* _RP1FAN_REG_H_ */
