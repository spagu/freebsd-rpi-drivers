/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * Finds the running board.  See rpi_detect.h.  The Pi 5 boots through a
 * UEFI firmware with ACPI and has no device tree, so it is known by its
 * SMBIOS product name.  The other boards are known by the device tree.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/kernel.h>

#include <dev/ofw/openfirm.h>
#include <dev/ofw/ofw_bus_subr.h>

#include "rpi_detect.h"

void
rpiSmbiosGet(struct rpiSmbios *s)
{

	s->product = kern_getenv("smbios.system.product");
	s->sku = kern_getenv("smbios.system.sku");
	s->biosVendor = kern_getenv("smbios.bios.vendor");
	s->biosVersion = kern_getenv("smbios.bios.version");
}

void
rpiSmbiosFree(struct rpiSmbios *s)
{

	freeenv(s->product);
	freeenv(s->sku);
	freeenv(s->biosVendor);
	freeenv(s->biosVersion);
	memset(s, 0, sizeof(*s));
}

const char *
rpiSmbiosText(const char *s)
{

	return (s != NULL ? s : "");
}

static bool
rpiRootCompatible(const char *compat, void *arg)
{
	phandle_t root = *(phandle_t *)arg;

	return (ofw_bus_node_is_compatible(root, compat) != 0);
}

enum rpiBoard
rpiBoardDetect(void)
{
	enum rpiBoard board;
	phandle_t root;
	char *product;

	product = kern_getenv("smbios.system.product");
	board = rpiBoardByProduct(product);
	freeenv(product);
	if (board != RPI_BOARD_UNKNOWN)
		return (board);

	root = OF_finddevice("/");
	if (root == -1)
		return (RPI_BOARD_UNKNOWN);
	return (rpiBoardByFdt(rpiRootCompatible, &root));
}
