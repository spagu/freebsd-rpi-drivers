/*
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * The version of the drivers, kept in every module as a string:
 * strings(1) on a .ko finds "rpi-drivers-version=<version>".  The number
 * comes from VERSION at the top of the repository through version.mk
 * (-DRPI_VERSION); this file holds none.
 */
#include <sys/cdefs.h>

#ifndef RPI_VERSION
#error "RPI_VERSION is set by common/version.mk from VERSION"
#endif

#ifndef __used
#define	__used	__attribute__((__used__))
#endif

static const char rpiVersionTag[] __used = "rpi-drivers-version=" RPI_VERSION;
