/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 spagu
 */

/*
 * rp1fan: the fan of the Raspberry Pi 5, driven by the CPU temperature.
 *
 * Once a second the module reads the SoC temperature, picks a level and
 * sets the fan's PWM duty.  This file holds the module events and the
 * timer; the sysctl tree is in rp1fan_sysctl.c, the decisions in
 * rp1fan_logic.c, the registers in rp1fan_hw.c.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/kernel.h>
#include <sys/module.h>
#include <sys/lock.h>
#include <sys/mutex.h>
#include <sys/callout.h>
#include <sys/sysctl.h>

#include "rpi_detect.h"
#include "rp1fan_var.h"
#include "rp1fan_map.h"
#include "rp1fan_reg.h"

struct rp1fanSoftc rp1fan;

/* One step of the controller.  Called with the mutex held. */
static void
rp1fanTick(void *arg __unused)
{
	struct rp1fanSoftc *sc = &rp1fan;
	int32_t milliC;
	bool ok;

	mtx_assert(&sc->mtx, MA_OWNED);

	ok = rp1fanTempFromRaw(rp1fanHwRawTemp(&sc->hw), &milliC);
	if (ok) {
		sc->temp = milliC;
		sc->state = rp1fanNextState(&sc->cfg, sc->state, milliC);
	} else
		sc->invalidReads++;

	if (ok && sc->sensorOk == 0)
		printf("rp1fan: temperature readings are back\n");
	if (!ok && sc->sensorOk != 0)
		printf("rp1fan: no valid temperature reading, "
		    "fan at full speed\n");
	sc->sensorOk = ok ? 1 : 0;

	sc->speed = rp1fanSpeed(&sc->cfg, sc->state, ok, sc->manual);
	rp1fanHwSetSpeed(&sc->hw, sc->speed);

	callout_reset(&sc->callout, hz, rp1fanTick, NULL);
}

/*
 * Refuse to touch registers on a machine that is not known to carry the
 * fan: the addresses mean something else there.  hw.rp1fan.force=1 in
 * the kernel environment skips both checks.
 */
static int
rp1fanCheckBoard(int force)
{
	char *product;
	bool known;

	product = kern_getenv("smbios.system.product");
	known = rpiBoardByProduct(product) == RPI_BOARD_PI5;
	if (!known)
		printf("rp1fan: board \"%s\" is not known%s\n",
		    product != NULL ? product : "(no SMBIOS product)",
		    force ? ", forced" : "; not loading");
	if (product != NULL)
		freeenv(product);
	return ((known || force) ? 0 : ENXIO);
}

static int
rp1fanCheckChip(const struct rp1fanHw *hw, int force)
{
	uint32_t id;

	id = rp1fanHwChipId(hw);
	if (id == RP1FAN_CHIP_ID)
		return (0);
	printf("rp1fan: chip identifier 0x%08x, expected 0x%08x%s\n",
	    id, RP1FAN_CHIP_ID, force ? ", forced" : "; not loading");
	return (force ? 0 : ENXIO);
}

static int
rp1fanLoad(void)
{
	struct rp1fanSoftc *sc = &rp1fan;
	unsigned long rp1Base = RP1FAN_RP1_BASE;
	int error, force = 0;

	TUNABLE_INT_FETCH("hw.rp1fan.force", &force);
	TUNABLE_ULONG_FETCH("hw.rp1fan.rp1_base", &rp1Base);

	error = rp1fanCheckBoard(force);
	if (error != 0)
		return (error);
	error = rp1fanMap(&sc->hw, rp1Base);
	if (error != 0) {
		printf("rp1fan: cannot map the registers\n");
		return (error);
	}
	error = rp1fanCheckChip(&sc->hw, force);
	if (error != 0) {
		rp1fanUnmap(&sc->hw);
		return (error);
	}

	rp1fanDefaults(&sc->cfg);
	sc->manual = RP1FAN_MANUAL_AUTO;
	sc->state = 0;
	sc->sensorOk = 1;
	mtx_init(&sc->mtx, "rp1fan", NULL, MTX_DEF);
	callout_init_mtx(&sc->callout, &sc->mtx, 0);

	/* Full speed until the first reading, a moment later, says less. */
	mtx_lock(&sc->mtx);
	rp1fanHwStart(&sc->hw, RP1FAN_SPEED_MAX);
	rp1fanTick(NULL);
	printf("rp1fan: RP1 at 0x%lx, %d.%d C, level %u, speed %u\n",
	    rp1Base, sc->temp / 1000, (sc->temp % 1000) / 100, sc->state,
	    sc->speed);
	mtx_unlock(&sc->mtx);

	rp1fanSysctlAttach(sc);
	return (0);
}

/*
 * After unload nothing watches the temperature, so the fan is left at
 * full speed rather than stopped.
 */
static int
rp1fanUnload(void)
{
	struct rp1fanSoftc *sc = &rp1fan;
	int error;

	error = rp1fanSysctlDetach(sc);
	if (error != 0)
		return (error);

	mtx_lock(&sc->mtx);
	callout_stop(&sc->callout);
	mtx_unlock(&sc->mtx);
	callout_drain(&sc->callout);

	rp1fanHwSetSpeed(&sc->hw, RP1FAN_SPEED_MAX);
	rp1fanUnmap(&sc->hw);
	mtx_destroy(&sc->mtx);
	printf("rp1fan: unloaded, fan left at full speed\n");
	return (0);
}

static int
rp1fanModEvent(module_t mod __unused, int event, void *arg __unused)
{

	switch (event) {
	case MOD_LOAD:
		return (rp1fanLoad());
	case MOD_UNLOAD:
		return (rp1fanUnload());
	default:
		return (EOPNOTSUPP);
	}
}

static moduledata_t rp1fanMod = {
	"rp1fan",
	rp1fanModEvent,
	NULL
};

DECLARE_MODULE(rp1fan, rp1fanMod, SI_SUB_DRIVERS, SI_ORDER_ANY);
MODULE_VERSION(rp1fan, 1);
