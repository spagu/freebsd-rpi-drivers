/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * The running board and what its boot firmware says about itself.
 * Kernel only; the rules are in rpi_board.h.
 */

#ifndef _RPI_DETECT_H_
#define	_RPI_DETECT_H_

#include "rpi_board.h"

/* SMBIOS strings from the kernel environment; NULL where there is none. */
struct rpiSmbios {
	char	*product;	/* smbios.system.product */
	char	*sku;		/* smbios.system.sku */
	char	*biosVendor;	/* smbios.bios.vendor */
	char	*biosVersion;	/* smbios.bios.version */
};

/* Fetch the strings; rpiSmbiosFree() gives them back. */
void		rpiSmbiosGet(struct rpiSmbios *s);
void		rpiSmbiosFree(struct rpiSmbios *s);

/* A string for a log line: "" in place of NULL. */
const char	*rpiSmbiosText(const char *s);

/* The running board: by SMBIOS product, then by device tree. */
enum rpiBoard	rpiBoardDetect(void);

#endif /* _RPI_DETECT_H_ */
