/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * The hw.rp1fan sysctl tree.  Names and meanings: README.md.
 *
 * The tree is created when the module is ready and removed before it
 * shuts down, so no handler runs without the mutex in place.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/kernel.h>
#include <sys/lock.h>
#include <sys/mutex.h>
#include <sys/callout.h>
#include <sys/sysctl.h>

#include "rp1fan_var.h"

/* A 32-bit field under the mutex; arg2 is the largest value accepted. */
static int
rp1fanSysctlWord(SYSCTL_HANDLER_ARGS)
{
	struct rp1fanSoftc *sc = &rp1fan;
	uint32_t *field = arg1;
	uint32_t value;
	int error;

	mtx_lock(&sc->mtx);
	value = *field;
	mtx_unlock(&sc->mtx);

	error = sysctl_handle_int(oidp, &value, 0, req);
	if (error != 0 || req->newptr == NULL)
		return (error);
	if (value > (uint32_t)arg2)
		return (EINVAL);

	mtx_lock(&sc->mtx);
	*field = value;
	mtx_unlock(&sc->mtx);
	return (0);
}

/*
 * hw.rp1fan.hyst: a write sets every level at once, a read gives the
 * value of level 1.  hyst0..hyst3 are the levels one by one.
 */
static int
rp1fanSysctlHystAll(SYSCTL_HANDLER_ARGS)
{
	struct rp1fanSoftc *sc = &rp1fan;
	uint32_t value;
	int error;

	mtx_lock(&sc->mtx);
	value = sc->cfg.hyst[0];
	mtx_unlock(&sc->mtx);

	error = sysctl_handle_int(oidp, &value, 0, req);
	if (error != 0 || req->newptr == NULL)
		return (error);
	if (value > RP1FAN_HYST_MAX)
		return (EINVAL);

	mtx_lock(&sc->mtx);
	rp1fanSetHyst(&sc->cfg, value);
	mtx_unlock(&sc->mtx);
	return (0);
}

/* hw.rp1fan.manual: -1 follows the sensor, 0-255 is a fixed speed. */
static int
rp1fanSysctlManual(SYSCTL_HANDLER_ARGS)
{
	struct rp1fanSoftc *sc = &rp1fan;
	int error, value;

	mtx_lock(&sc->mtx);
	value = sc->manual;
	mtx_unlock(&sc->mtx);

	error = sysctl_handle_int(oidp, &value, 0, req);
	if (error != 0 || req->newptr == NULL)
		return (error);
	if (value < RP1FAN_MANUAL_AUTO || value > RP1FAN_SPEED_MAX)
		return (EINVAL);

	mtx_lock(&sc->mtx);
	sc->manual = value;
	mtx_unlock(&sc->mtx);
	return (0);
}

/* hw.rp1fan.temp: signed, so it has its own type and format. */
static int
rp1fanSysctlTemp(SYSCTL_HANDLER_ARGS)
{
	struct rp1fanSoftc *sc = &rp1fan;
	int value;

	mtx_lock(&sc->mtx);
	value = sc->temp;
	mtx_unlock(&sc->mtx);
	return (sysctl_handle_int(oidp, &value, 0, req));
}

/* hw.rp1fan.rpm: read from the chip when asked. */
static int
rp1fanSysctlRpm(SYSCTL_HANDLER_ARGS)
{
	struct rp1fanSoftc *sc = &rp1fan;
	uint32_t value;

	mtx_lock(&sc->mtx);
	value = rp1fanHwRpm(&sc->hw);
	mtx_unlock(&sc->mtx);
	return (sysctl_handle_int(oidp, &value, 0, req));
}

/*
 * One unsigned word with an upper limit.  A macro, because SYSCTL_ADD_PROC
 * checks its access flags at compile time and so needs them constant.
 */
#define	RP1FAN_ADD_WORD(sc, node, name, access, field, max, descr)	\
	SYSCTL_ADD_PROC(&(sc)->sysctlCtx, SYSCTL_CHILDREN(node), OID_AUTO, \
	    (name), CTLTYPE_UINT | (access) | CTLFLAG_MPSAFE, (field), (max), \
	    rp1fanSysctlWord, "IU", (descr))

void
rp1fanSysctlAttach(struct rp1fanSoftc *sc)
{
	struct sysctl_oid *node;
	char name[16];
	int i;

	sysctl_ctx_init(&sc->sysctlCtx);
	node = SYSCTL_ADD_NODE(&sc->sysctlCtx, SYSCTL_STATIC_CHILDREN(_hw),
	    OID_AUTO, "rp1fan", CTLFLAG_RD | CTLFLAG_MPSAFE, NULL,
	    "Raspberry Pi 5 fan");
	if (node == NULL)
		return;

	SYSCTL_ADD_PROC(&sc->sysctlCtx, SYSCTL_CHILDREN(node), OID_AUTO,
	    "temp", CTLTYPE_INT | CTLFLAG_RD | CTLFLAG_MPSAFE, NULL, 0,
	    rp1fanSysctlTemp, "I", "CPU temperature (milli-degrees C)");
	SYSCTL_ADD_PROC(&sc->sysctlCtx, SYSCTL_CHILDREN(node), OID_AUTO,
	    "rpm", CTLTYPE_UINT | CTLFLAG_RD | CTLFLAG_MPSAFE, NULL, 0,
	    rp1fanSysctlRpm, "IU", "Fan speed reported by the chip (RPM)");
	SYSCTL_ADD_PROC(&sc->sysctlCtx, SYSCTL_CHILDREN(node), OID_AUTO,
	    "manual", CTLTYPE_INT | CTLFLAG_RW | CTLFLAG_MPSAFE, NULL, 0,
	    rp1fanSysctlManual, "I",
	    "Fixed speed 0-255, or -1 to follow the temperature");
	SYSCTL_ADD_PROC(&sc->sysctlCtx, SYSCTL_CHILDREN(node), OID_AUTO,
	    "hyst", CTLTYPE_UINT | CTLFLAG_RW | CTLFLAG_MPSAFE, NULL, 0,
	    rp1fanSysctlHystAll, "IU",
	    "Sets the hysteresis of all levels (milli-degrees C)");

	RP1FAN_ADD_WORD(sc, node, "state", CTLFLAG_RD, &sc->state, 0,
	    "Level in effect (0 = stopped)");
	RP1FAN_ADD_WORD(sc, node, "speed", CTLFLAG_RD, &sc->speed, 0,
	    "Speed in effect (0-255)");
	RP1FAN_ADD_WORD(sc, node, "sensor_ok", CTLFLAG_RD, &sc->sensorOk, 0,
	    "1 if the last sensor reading was valid");
	RP1FAN_ADD_WORD(sc, node, "invalid_reads", CTLFLAG_RD,
	    &sc->invalidReads, 0, "Sensor readings that were not valid");

	for (i = 0; i < RP1FAN_LEVELS; i++) {
		snprintf(name, sizeof(name), "trip%d", i);
		RP1FAN_ADD_WORD(sc, node, name, CTLFLAG_RW, &sc->cfg.trip[i],
		    RP1FAN_TRIP_MAX, "Level threshold (milli-degrees C)");
		snprintf(name, sizeof(name), "speed%d", i);
		RP1FAN_ADD_WORD(sc, node, name, CTLFLAG_RW, &sc->cfg.speed[i],
		    RP1FAN_SPEED_MAX, "Level speed (0-255)");
		snprintf(name, sizeof(name), "hyst%d", i);
		RP1FAN_ADD_WORD(sc, node, name, CTLFLAG_RW, &sc->cfg.hyst[i],
		    RP1FAN_HYST_MAX, "Level hysteresis (milli-degrees C)");
	}
}

int
rp1fanSysctlDetach(struct rp1fanSoftc *sc)
{

	return (sysctl_ctx_free(&sc->sysctlCtx));
}
