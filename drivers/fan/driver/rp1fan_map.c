/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * Mapping of the fan's register blocks.  See rp1fan_map.h.
 *
 * The module attaches to no device: under the UEFI firmware FreeBSD sees
 * neither a device tree node nor a PCI device for RP1, so there is no
 * bus resource to ask for.  The blocks are mapped by physical address.
 */

#include <sys/param.h>
#include <sys/systm.h>

#include <vm/vm.h>
#include <vm/pmap.h>

#include "rp1fan_map.h"
#include "rp1fan_reg.h"

static volatile uint32_t *
rp1fanMapBlock(vm_paddr_t address)
{

	return (pmap_mapdev_attr(address, RP1FAN_BLOCK_SIZE,
	    VM_MEMATTR_DEVICE));
}

static void
rp1fanUnmapBlock(volatile uint32_t **block)
{

	if (*block == NULL)
		return;
	pmap_unmapdev(__DEVOLATILE(void *, *block), RP1FAN_BLOCK_SIZE);
	*block = NULL;
}

int
rp1fanMap(struct rp1fanHw *hw, unsigned long rp1Base)
{

	hw->avs = rp1fanMapBlock(RP1FAN_AVS_BASE);
	hw->sys = rp1fanMapBlock(rp1Base + RP1FAN_SYS_OFF);
	hw->clk = rp1fanMapBlock(rp1Base + RP1FAN_CLK_OFF);
	hw->pwm = rp1fanMapBlock(rp1Base + RP1FAN_PWM_OFF);
	hw->gpio = rp1fanMapBlock(rp1Base + RP1FAN_GPIO_OFF);
	hw->pads = rp1fanMapBlock(rp1Base + RP1FAN_PADS_OFF);

	if (hw->avs == NULL || hw->sys == NULL || hw->clk == NULL ||
	    hw->pwm == NULL || hw->gpio == NULL || hw->pads == NULL) {
		rp1fanUnmap(hw);
		return (ENOMEM);
	}
	return (0);
}

void
rp1fanUnmap(struct rp1fanHw *hw)
{

	rp1fanUnmapBlock(&hw->avs);
	rp1fanUnmapBlock(&hw->sys);
	rp1fanUnmapBlock(&hw->clk);
	rp1fanUnmapBlock(&hw->pwm);
	rp1fanUnmapBlock(&hw->gpio);
	rp1fanUnmapBlock(&hw->pads);
}
