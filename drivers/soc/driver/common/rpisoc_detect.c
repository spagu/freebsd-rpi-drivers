/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * The profile of the running board, and mapping blocks by physical
 * address.  See rpisoc_detect.h.  Under the Pi 5's UEFI firmware FreeBSD has no
 * device tree and the ACPI tables list none of these blocks, so there
 * is no bus resource to ask for: the blocks are mapped by address.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/kernel.h>

#include <vm/vm.h>
#include <vm/pmap.h>

#include "rpi_detect.h"
#include "rpisoc_detect.h"

const struct rpisocProfile *
rpisocDetect(void)
{

	return (rpisocProfileOf(rpiBoardDetect()));
}

volatile uint32_t *
rpisocMap(uint64_t paddr)
{
	vm_paddr_t page = trunc_page(paddr);
	char *va;

	va = pmap_mapdev_attr(page, RPISOC_BLOCK_SIZE + (paddr - page),
	    VM_MEMATTR_DEVICE);
	if (va == NULL)
		return (NULL);
	return ((volatile uint32_t *)(va + (paddr - page)));
}

void
rpisocUnmap(volatile uint32_t *regs, uint64_t paddr)
{
	vm_paddr_t page = trunc_page(paddr);

	if (regs == NULL)
		return;
	pmap_unmapdev(__DEVOLATILE(char *, regs) - (paddr - page),
	    RPISOC_BLOCK_SIZE + (paddr - page));
}
