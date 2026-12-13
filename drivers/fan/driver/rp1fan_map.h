/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* Mapping of the fan's register blocks into the kernel (kernel only). */

#ifndef _RP1FAN_MAP_H_
#define	_RP1FAN_MAP_H_

#include "rp1fan_hw.h"

/* Map all blocks; rp1Base is where the firmware put RP1.  0 or ENOMEM. */
int	rp1fanMap(struct rp1fanHw *hw, unsigned long rp1Base);

/* Unmap what is mapped.  Safe on a partly mapped or zeroed structure. */
void	rp1fanUnmap(struct rp1fanHw *hw);

#endif /* _RP1FAN_MAP_H_ */
