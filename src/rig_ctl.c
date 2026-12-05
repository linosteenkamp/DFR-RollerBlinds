/**
 * @file rig_ctl.c
 * @brief The dispatcher core of the test rig. All the decisions of the rig
 *        occur here. Refer to rig_ctl.h for the concurrency rule.
 */
#include "rig_ctl.h"

#include <stdio.h>
#include <string.h>

#include "tmc2209.h"

/* QoS and retain for each topic (refer to the MQTT topics in the spec). */
#define QOS_MOVE   0
#define QOS_EVENT  1
#define QOS_STATUS 1
#define QOS_REPLY  1

/* IRUN for each unit (spec, "Driver settings"). Vref is 1.92 V. */
static const rig_unit_t UNITS[RIG_UNIT_COUNT] = {
    { .motor = "17HS4401", .irun = 31 },   /* 1.36 A RMS */
    { .motor = "42HS60",   .irun = 27 },   /* 1.19 A RMS */
};

const rig_unit_t *rig_unit(uint8_t unit)
{
    if (unit < 1 || unit > RIG_UNIT_COUNT) return NULL;
    return &UNITS[unit - 1];
}

/* ---------------------------------------------------------------- publish */

static void reply(rig_t *r, bool ok, const char *text)
{
    rig_record_t rec = { .topic = RIG_TOPIC_REPLY, .unit = r->unit,
                         .reply = { .ok = ok } };
    snprintf(rec.reply.text, sizeof rec.reply.text, "%s", text);
    (void)r->io->publish(&rec, QOS_REPLY, false);
}

static void publish_event(rig_t *r, const char *name, const char *text)
{
    rig_record_t rec = { .topic = RIG_TOPIC_EVENT, .unit = r->unit,
                         .event = { .drv_status = r->drv_status } };
    snprintf(rec.event.name, sizeof rec.event.name, "%s", name);
    snprintf(rec.event.text, sizeof rec.event.text, "%s", text);
    (void)r->io->publish(&rec, QOS_EVENT, false);
}

static void publish_status(rig_t *r)
{
    int32_t pos = (r->state == RIG_STATE_MOVING) ? r->io->motion_steps() : r->pos;
    const rig_unit_t *u = rig_unit(r->unit);
    rig_record_t rec = { .topic = RIG_TOPIC_STATUS, .unit = r->unit,
                         .status = { .state = r->state, .position = pos,
                                     .driver = r->drv, .enabled = r->enabled,
                                     .spread = r->spread,
                                     .home_required = r->home_required,
                                     .drv_status = r->drv_status,
                                     .sg_result = r->sg_result } };
    snprintf(rec.status.motor, sizeof rec.status.motor, "%s", u ? u->motor : "");
    (void)r->io->publish(&rec, QOS_STATUS, true);
}

/* ----------------------------------------------------------------- driver */

static bool drv_fail(rig_t *r, const char *what, uint8_t reg, rig_err_t err)
{
    snprintf(r->drv_msg, sizeof r->drv_msg, "%s 0x%02x failed (0x%x)",
             what, (unsigned)reg, (unsigned)err);
    return false;
}

static bool rd(rig_t *r, uint8_t reg, uint32_t *v)
{
    rig_err_t err = r->io->drv_read(reg, v);
    return err == RIG_OK ? true : drv_fail(r, "read", reg, err);
}

static bool wr(rig_t *r, uint8_t reg, uint32_t v)
{
    rig_err_t err = r->io->drv_write(reg, v);
    return err == RIG_OK ? true : drv_fail(r, "write", reg, err);
}

static bool check(rig_t *r, uint8_t reg, uint32_t want)
{
    uint32_t got;
    if (!rd(r, reg, &got)) return false;
    if (got == want) return true;
    snprintf(r->drv_msg, sizeof r->drv_msg, "reg 0x%02x reads 0x%08lx, wrote 0x%08lx",
             (unsigned)reg, (unsigned long)got, (unsigned long)want);
    return false;
}

/* Write all the registers, then read them back. IHOLD_IRUN, TPOWERDOWN
 * and TPWMTHRS are write-only: IFCNT must count each write. Returns false
 * and sets drv_msg when a step fails. */
static bool configure(rig_t *r)
{
    const rig_unit_t *u = rig_unit(r->unit);
    if (u == NULL) {
        snprintf(r->drv_msg, sizeof r->drv_msg, "no unit: send unit 1 or unit 2");
        return false;
    }
    uint32_t cnt0, chop, cnt1;
    if (!rd(r, TMC_REG_IFCNT, &cnt0)) return false;
    if (!rd(r, TMC_REG_CHOPCONF, &chop)) return false;
    const uint32_t gconf = tmc_gconf(r->spread);
    const uint32_t chop_w = tmc_chopconf(chop);
    const struct { uint8_t reg; uint32_t v; } W[] = {
        { TMC_REG_GCONF,      gconf },
        { TMC_REG_IHOLD_IRUN, tmc_ihold_irun(RIG_IHOLD, u->irun, RIG_IHOLDDELAY) },
        { TMC_REG_TPOWERDOWN, TMC_TPOWERDOWN_DEFAULT },
        { TMC_REG_TPWMTHRS,   0 },
        { TMC_REG_CHOPCONF,   chop_w },
        { TMC_REG_GSTAT,      TMC_GSTAT_ALL },   /* clear reset, drv_err, uv_cp */
    };
    const int nw = (int)(sizeof W / sizeof W[0]);
    for (int i = 0; i < nw; i++) {
        if (!wr(r, W[i].reg, W[i].v)) return false;
    }
    if (!rd(r, TMC_REG_IFCNT, &cnt1)) return false;
    if (((cnt1 - cnt0) & 0xFF) != (uint32_t)nw) {
        snprintf(r->drv_msg, sizeof r->drv_msg, "IFCNT counted %lu of %d writes",
                 (unsigned long)((cnt1 - cnt0) & 0xFF), nw);
        return false;
    }
    if (!check(r, TMC_REG_GCONF, gconf)) return false;
    if (!check(r, TMC_REG_CHOPCONF, chop_w)) return false;
    r->drv_msg[0] = '\0';
    return true;
}

/* Stop the current move, if there is one. The motor decelerates. */
static void stop_move(rig_t *r)
{
    if (r->state == RIG_STATE_MOVING && !r->stop_sent) {
        r->io->motion_stop();
        r->stop_sent = true;
    }
}

/* Configure the driver. On success: READY. On failure: DOWN. Publishes
 * an event at a change to or from READY. */
static bool bring_up(rig_t *r)
{
    rig_drv_t before = r->drv;
    r->read_fails = 0;
    r->ol_reads = 0;
    if (configure(r)) {
        r->drv = RIG_DRV_READY;
        if (before != RIG_DRV_READY) publish_event(r, "driver_ready", "");
        return true;
    }
    r->drv = RIG_DRV_DOWN;
    if (before == RIG_DRV_READY) publish_event(r, "driver_down", r->drv_msg);
    return false;
}

static void go_down(rig_t *r, const char *why)
{
    stop_move(r);
    r->drv = RIG_DRV_DOWN;
    snprintf(r->drv_msg, sizeof r->drv_msg, "%s", why);
    publish_event(r, "driver_down", why);
    publish_status(r);
}

/* A driver fault: disable the driver and stop. `continue` restarts. */
static void fault(rig_t *r, const char *why)
{
    stop_move(r);
    r->io->drv_hold(false);
    r->enabled = false;
    r->drv = RIG_DRV_FAULT;
    snprintf(r->drv_msg, sizeof r->drv_msg, "%s", why);
    publish_event(r, "driver_fault", why);
    publish_status(r);
}

static void handle_tick(rig_t *r)
{
    if (r->unit == 0 || r->drv == RIG_DRV_FAULT) return;
    if (r->drv == RIG_DRV_DOWN) {
        if (bring_up(r)) publish_status(r);
        return;
    }

    /* READY: look for a reset (VM was off) and for faults. */
    uint32_t gstat, st, sg;
    if (r->io->drv_read(TMC_REG_GSTAT, &gstat) != RIG_OK ||
        r->io->drv_read(TMC_REG_DRV_STATUS, &st) != RIG_OK ||
        r->io->drv_read(TMC_REG_SG_RESULT, &sg) != RIG_OK) {
        if (++r->read_fails >= RIG_READ_FAILS) go_down(r, "the driver does not reply");
        return;
    }
    r->read_fails = 0;
    r->drv_status = st;
    r->sg_result  = sg;

    if (st & TMC_DRV_OT)    { fault(r, "overtemperature (ot)"); return; }
    if (st & TMC_DRV_SHORT) { fault(r, "short circuit (s2g or s2vs)"); return; }
    if (gstat & TMC_GSTAT_DRV_ERR) { fault(r, "the driver shut down (drv_err)"); return; }

    bool slow = r->state == RIG_STATE_MOVING &&
                r->move_interval_us >= RIG_OL_MIN_INTERVAL_US;
    r->ol_reads = (slow && (st & TMC_DRV_OPEN)) ? (uint8_t)(r->ol_reads + 1) : 0;
    if (r->ol_reads >= RIG_OL_READS) { fault(r, "open load (ola or olb)"); return; }

    if (gstat & TMC_GSTAT_RESET) {
        /* The registers went back to their reset values. Stop, because the
         * current and the mode are not the rig settings now. */
        stop_move(r);
        (void)bring_up(r);   /* it publishes driver_down when it fails */
        publish_status(r);
    }
}

/* ---------------------------------------------------------------- commands */

static void handle_move(rig_t *r, const rig_cmd_t *c)
{
    char msg[RIG_MSG_LEN];
    if (r->state != RIG_STATE_IDLE) {
        reply(r, false, "move: busy, a move is not complete");
        return;
    }
    if (r->unit == 0) {
        reply(r, false, "move: no unit, send unit 1 or unit 2");
        return;
    }
    if (r->drv == RIG_DRV_FAULT) {
        snprintf(msg, sizeof msg, "move: driver fault (%s), send continue", r->drv_msg);
        reply(r, false, msg);
        return;
    }
    if (r->drv != RIG_DRV_READY) {
        snprintf(msg, sizeof msg, "move: the driver is not ready (%s)", r->drv_msg);
        reply(r, false, msg);
        return;
    }
    if (c->interval_us < r->cfg.min_interval_us ||
        c->interval_us > r->cfg.max_interval_us) {
        snprintf(msg, sizeof msg, "move: interval_us must be %lu..%lu",
                 (unsigned long)r->cfg.min_interval_us,
                 (unsigned long)r->cfg.max_interval_us);
        reply(r, false, msg);
        return;
    }
    int64_t dist = c->steps < 0 ? -(int64_t)c->steps : (int64_t)c->steps;
    if (dist == 0 || dist > r->cfg.hard_cap) {
        snprintf(msg, sizeof msg, "move: steps must be 1..%ld (+ or -)",
                 (long)r->cfg.hard_cap);
        reply(r, false, msg);
        return;
    }
    int64_t target = (int64_t)r->pos + c->steps;
    if (target < INT32_MIN || target > INT32_MAX) {
        reply(r, false, "move: the target is out of range");
        return;
    }

    /* The driver holds after the move, until `release` or a driver fault. */
    r->io->drv_hold(true);
    motion_profile_t prof = { .cruise_us   = c->interval_us,
                              .start_us    = r->cfg.start_us,
                              .accel_steps = r->cfg.accel_steps };
    rig_err_t err = r->io->motion_start(r->pos, (int32_t)target, &prof,
                                        r->cfg.hard_cap);
    if (err != RIG_OK) {
        snprintf(msg, sizeof msg, "move: motion_start failed (0x%x)", (unsigned)err);
        reply(r, false, msg);
        return;
    }
    r->enabled          = true;
    r->state            = RIG_STATE_MOVING;
    r->move_from        = r->pos;
    r->move_target      = (int32_t)target;
    r->move_interval_us = c->interval_us;
    r->stop_sent        = false;
    r->ol_reads         = 0;
    publish_status(r);
}

static void handle_stop(rig_t *r)
{
    if (r->state != RIG_STATE_MOVING) {
        reply(r, true, "stop: not moving");
        return;
    }
    stop_move(r);
    reply(r, true, "stop: the motor decelerates");
}

static void handle_status(rig_t *r)
{
    /* Read the driver now, so that the status is not one second old. */
    if (r->drv == RIG_DRV_READY) {
        uint32_t v;
        if (r->io->drv_read(TMC_REG_DRV_STATUS, &v) == RIG_OK) r->drv_status = v;
        if (r->io->drv_read(TMC_REG_SG_RESULT, &v) == RIG_OK) r->sg_result = v;
    }
    publish_status(r);
}

static void handle_unit(rig_t *r, uint8_t unit)
{
    char msg[RIG_MSG_LEN];
    const rig_unit_t *u = rig_unit(unit);
    if (u == NULL) {
        reply(r, false, "unit: the unit must be 1 or 2");
        return;
    }
    if (r->state != RIG_STATE_IDLE) {
        reply(r, false, "unit: stop first");
        return;
    }
    rig_err_t err = r->io->save_unit(unit);
    if (err != RIG_OK) {
        snprintf(msg, sizeof msg, "unit: NVS save failed (0x%x), the unit did not change",
                 (unsigned)err);
        reply(r, false, msg);
        return;
    }
    r->unit = unit;
    r->home_required = true;
    /* The new IRUN goes to the driver now. A fault stays until `continue`. */
    if (r->drv != RIG_DRV_FAULT) (void)bring_up(r);
    snprintf(msg, sizeof msg, "unit: %u (%s, IRUN %u), driver %s, a home step is required",
             (unsigned)unit, u->motor, (unsigned)u->irun, rig_drv_name(r->drv));
    reply(r, true, msg);
    publish_status(r);
}

static void handle_release(rig_t *r)
{
    if (r->state != RIG_STATE_IDLE) {
        reply(r, false, "release: stop first");
        return;
    }
    r->io->drv_hold(false);
    r->enabled = false;
    reply(r, true, "release: the driver is disabled");
    publish_status(r);
}

static void handle_continue(rig_t *r)
{
    char msg[RIG_MSG_LEN];
    if (r->drv != RIG_DRV_FAULT) {
        reply(r, true, "continue: no fault");
        return;
    }
    if (bring_up(r)) {
        reply(r, true, "continue: the driver is ready");
    } else {
        snprintf(msg, sizeof msg, "continue: the driver is not ready (%s)", r->drv_msg);
        reply(r, false, msg);
    }
    publish_status(r);
}

static void handle_mode(rig_t *r, bool spread)
{
    char msg[RIG_MSG_LEN];
    if (r->state != RIG_STATE_IDLE) {
        reply(r, false, "mode: stop first");
        return;
    }
    r->spread = spread;
    if (r->drv == RIG_DRV_READY && !bring_up(r)) {
        snprintf(msg, sizeof msg, "mode: the driver is not ready (%s)", r->drv_msg);
        reply(r, false, msg);
    } else {
        reply(r, true, spread ? "mode: SpreadCycle" : "mode: StealthChop2");
    }
    publish_status(r);
}

static void handle_motion_done(rig_t *r, int32_t steps, bool completed)
{
    /* Only a move that rig_ctl started can end. Ignore an item that
     * comes when no move is in progress. */
    if (r->state != RIG_STATE_MOVING) return;
    r->pos   = steps;
    r->state = RIG_STATE_IDLE;
    /* drv_hold(false) during the move (a fault) disabled the driver at the
     * end of the move. */
    if (r->drv == RIG_DRV_FAULT) r->enabled = false;
    rig_record_t rec = { .topic = RIG_TOPIC_MOVE, .unit = r->unit,
                         .move = { .from = r->move_from, .target = r->move_target,
                                   .end = steps, .interval_us = r->move_interval_us,
                                   .completed = completed } };
    (void)r->io->publish(&rec, QOS_MOVE, false);
    publish_status(r);
}

void rig_init(rig_t *r, const rig_ports_t *io, const rig_config_t *cfg)
{
    memset(r, 0, sizeof *r);
    r->io    = io;
    r->cfg   = *cfg;
    r->state = RIG_STATE_IDLE;
    r->drv   = RIG_DRV_DOWN;
    r->unit  = rig_unit(cfg->unit) ? cfg->unit : 0;
    /* The position after a boot is not known. The home step (ticket #35)
     * sets it. */
    r->home_required = true;
    snprintf(r->drv_msg, sizeof r->drv_msg, "%s",
             r->unit ? "not configured yet" : "no unit: send unit 1 or unit 2");
}

void rig_handle(rig_t *r, const rig_event_t *ev)
{
    switch (ev->type) {
    case RIG_EVT_CMD:
        switch (ev->cmd.type) {
        case RIG_CMD_MOVE:     handle_move(r, &ev->cmd);       break;
        case RIG_CMD_STOP:     handle_stop(r);                 break;
        case RIG_CMD_STATUS:   handle_status(r);               break;
        case RIG_CMD_UNIT:     handle_unit(r, ev->cmd.unit);   break;
        case RIG_CMD_RELEASE:  handle_release(r);              break;
        case RIG_CMD_CONTINUE: handle_continue(r);             break;
        case RIG_CMD_MODE:     handle_mode(r, ev->cmd.spread); break;
        }
        break;
    case RIG_EVT_BAD_CMD:
        reply(r, false, ev->error);
        break;
    case RIG_EVT_MOTION_DONE:
        handle_motion_done(r, ev->done.steps, ev->done.completed);
        break;
    case RIG_EVT_TICK:
        handle_tick(r);
        break;
    }
}
