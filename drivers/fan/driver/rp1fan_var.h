/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/* State of the module, shared by its kernel files (kernel only). */

#ifndef _RP1FAN_VAR_H_
#define	_RP1FAN_VAR_H_

#include "rp1fan_hw.h"
#include "rp1fan_logic.h"

/* Everything below hw is protected by mtx. */
struct rp1fanSoftc {
	struct mtx		mtx;
	struct callout		callout;	/* the one-second step */
	struct sysctl_ctx_list	sysctlCtx;
	struct rp1fanHw		hw;
	struct rp1fanConfig	cfg;
	int			manual;		/* -1, or a fixed speed */
	int32_t			temp;		/* last valid, milli-deg C */
	uint32_t		state;		/* level, 0..RP1FAN_LEVELS */
	uint32_t		speed;		/* speed in effect, 0-255 */
	uint32_t		sensorOk;	/* last reading was valid */
	uint32_t		invalidReads;
};

extern struct rp1fanSoftc rp1fan;

/* The hw.rp1fan tree.  Detach fails while a handler is still running. */
void	rp1fanSysctlAttach(struct rp1fanSoftc *sc);
int	rp1fanSysctlDetach(struct rp1fanSoftc *sc);

#endif /* _RP1FAN_VAR_H_ */
