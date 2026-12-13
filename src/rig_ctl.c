/**
 * @file rig_ctl.c
 * @brief The dispatcher core of the test rig. All the decisions of the rig
 *        occur here. Refer to rig_ctl.h for the concurrency rule.
 */
#include "rig_ctl.h"

#include <stdio.h>
#include <string.h>

#include "skip_check.h"
#include "tmc2209.h"

/* QoS and retain for each topic (refer to the MQTT topics in the spec). */
#define QOS_MOVE   0
#define QOS_EVENT  1
#define QOS_STATUS 1
#define QOS_REPLY  1
#define QOS_LOSS   1
#define QOS_RESULT 1   /* baseline, backlash and summary */

/* IRUN for each unit (spec, "Driver settings"). Vref is 1.92 V.
 * Unit 2 has no motor now. Its IRUN is a low current (1.19 A RMS) that
 * is safe for a NEMA 17 motor of 1.2 A or more. Set the motor and IRUN
 * when a new motor is installed. */
static const rig_unit_t UNITS[RIG_UNIT_COUNT] = {
    { .motor = "17HS4401",   .irun = 31 },   /* 1.36 A RMS */
    { .motor = "unassigned", .irun = 27 },   /* 1.19 A RMS */
};

const rig_unit_t *rig_unit(uint8_t unit)
{
    if (unit < 1 || unit > RIG_UNIT_COUNT) return NULL;
    return &UNITS[unit - 1];
}

/* ---------------------------------------------------------------- publish */

/* Publish a record of a unit or the status: it carries the weight. */
static void pub(rig_t *r, rig_record_t *rec, uint8_t qos, bool retain)
{
    rec->weight_g = r->weight_g;
    (void)r->io->publish(rec, qos, retain);
}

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
    pub(r, &rec, QOS_EVENT, false);
}

/* The data of the installed unit, or NULL with no unit. */
static rig_unit_data_t *cur_ud(rig_t *r)
{
    return (r->unit >= 1 && r->unit <= RIG_UNIT_COUNT) ? &r->ud[r->unit - 1] : NULL;
}

static void save_ud(rig_t *r)
{
    rig_unit_data_t *d = cur_ud(r);
    if (d == NULL) return;
    d->version = RIG_UNIT_DATA_VERSION;
    r->ud_saved_run_s[r->unit - 1] = d->totals.run_s;
    (void)r->io->save_unit_data(r->unit, d);   /* a failed save: the data stays in RAM */
}

/* Add an entry to the fault log of the installed unit, and save the data
 * (spec: the summary is saved at each event). */
static void log_fault(rig_t *r, rig_fault_kind_t kind, int32_t value)
{
    rig_unit_data_t *d = cur_ud(r);
    if (d == NULL) return;
    d->log[d->log_next] = (rig_fault_t){ .time = r->io->now_s(), .value = value,
                                         .kind = (uint8_t)kind };
    d->log_next = (uint8_t)((d->log_next + 1) % RIG_FAULT_LOG);
    if (d->log_count < RIG_FAULT_LOG) d->log_count++;
    d->totals.faults++;
    save_ud(r);
}

static const char *proc_name(rig_proc_t p)
{
    switch (p) {
    case RIG_PROC_NONE:     return "none";
    case RIG_PROC_BASELINE: return "baseline";
    case RIG_PROC_BACKLASH: return "backlash";
    }
    return "none";
}

/* The tolerance of the installed unit, in microsteps. */
static int32_t cur_tol(const rig_t *r)
{
    return (r->unit >= 1 && r->unit <= RIG_UNIT_COUNT) ? r->tol[r->unit - 1] : RIG_TOL_DEFAULT;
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
                                     .sg_result = r->sg_result,
                                     .limit_open = r->limit_open,
                                     .limit_fault = r->limit_fault,
                                     .homing = r->home != RIG_HOME_NONE,
                                     .temp_valid = r->temp_valid,
                                     .temp_c10 = r->temp_c10,
                                     .paused = r->paused,
                                     .angle = -1,
                                     .magnet = RIG_MAG_NO_REPLY,
                                     .tolerance = cur_tol(r),
                                     .procedure = proc_name(r->proc) } };
    const rig_unit_data_t *d = cur_ud(r);
    if (d != NULL) {
        rec.status.baseline_required = !d->has_baseline;
        rec.status.totals = d->totals;
    }
    uint16_t raw;
    rig_magnet_t mag;
    if (r->io->enc_read(&raw, &mag)) {
        rec.status.angle  = (int16_t)raw;
        rec.status.magnet = mag;
    }
    snprintf(rec.status.motor, sizeof rec.status.motor, "%s", u ? u->motor : "");
    pub(r, &rec, QOS_STATUS, true);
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

/* Stop the current move, if there is one. The motor decelerates. This
 * also ends a home step. */
static void stop_move(rig_t *r)
{
    if (r->home != RIG_HOME_NONE) r->home_abort = true;
    if (r->proc != RIG_PROC_NONE) r->proc_abort = true;
    if (r->state == RIG_STATE_MOVING && !r->stop_sent) {
        r->io->motion_stop();
        r->stop_sent = true;
    }
}

/* Stop the current move at the next step, with no ramp. The driver
 * holds. The caller decides if this ends a home step. */
static void halt_move(rig_t *r)
{
    if (r->state == RIG_STATE_MOVING) {
        r->io->motion_halt();
        r->stop_sent = true;
    }
}

static bool is_up(int32_t steps)
{
    return (int64_t)steps * RIG_UP > 0;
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
    log_fault(r, RIG_FLT_DRIVER_DOWN, 0);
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
    log_fault(r, RIG_FLT_DRIVER, (int32_t)r->drv_status);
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
    r->otpw       = (st & TMC_DRV_OTPW) != 0;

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

/* ------------------------------------------------------ temperature pause */

/* A temperature in 0.1 °C as text, for example "65.0". */
static const char *c10_text(int16_t c10, char out[12])
{
    int v = c10 < 0 ? -c10 : c10;
    snprintf(out, 12, "%s%d.%d", c10 < 0 ? "-" : "", v / 10, v % 10);
    return out;
}

/* Hysteresis: hot at or above the pause limit, until below the resume limit. */
static void eval_hot(rig_t *r)
{
    if (!r->temp_valid) return;   /* "no temperature" has its own pause */
    if (r->hot) {
        if (r->temp_c10 < r->resume_c10) r->hot = false;
    } else if (r->temp_c10 >= r->pause_c10) {
        r->hot = true;
    }
}

/* Set or clear the pause. The pause never stops a move: the current move
 * finishes, and no new move starts until the pause ends. */
static void update_pause(rig_t *r)
{
    char why[RIG_MSG_LEN] = "";
    char a[12], b[12], c[12];
    if (r->hot) {
        snprintf(why, sizeof why, "motor case %s C, the limit is %s C (continue below %s C)",
                 c10_text(r->temp_c10, a), c10_text(r->pause_c10, b),
                 c10_text(r->resume_c10, c));
    } else if (r->temp_age_s >= RIG_TEMP_TIMEOUT_S) {
        snprintf(why, sizeof why, "no temperature for %d s (DS18B20)", RIG_TEMP_TIMEOUT_S);
    } else if (r->otpw) {
        snprintf(why, sizeof why, "driver prewarning (otpw)");
    }
    bool want = why[0] != '\0';
    if (want == r->paused) {
        if (want) snprintf(r->pause_why, sizeof r->pause_why, "%s", why);
        return;
    }
    r->paused = want;
    if (want) {
        snprintf(r->pause_why, sizeof r->pause_why, "%s", why);
        publish_event(r, "pause", why);
    } else {
        r->pause_why[0] = '\0';
        publish_event(r, "resume", "");
    }
    publish_status(r);
}

static void handle_temp(rig_t *r, bool valid, int16_t c10)
{
    /* 85.0 C is the power-on value of a DS18B20 that did not convert. */
    if (valid && c10 != 850) {
        r->temp_valid = true;
        r->temp_c10   = c10;
        r->temp_age_s = 0;
        eval_hot(r);
    }
    update_pause(r);
}

/* Each second (after the driver check). */
static void temp_tick(rig_t *r)
{
    if (r->drv != RIG_DRV_READY) r->otpw = false;
    if (r->temp_age_s < UINT8_MAX) r->temp_age_s++;
    if (r->temp_age_s >= RIG_TEMP_TIMEOUT_S) r->temp_valid = false;
    update_pause(r);
}

/* ---------------------------------------------------------------- commands */

/* Store the run state for the interrupted-run check at the next boot. At
 * the end of a move, the position counts only with a good angle. */
static void save_run_state(rig_t *r, bool moving)
{
    rig_run_t run = { .moving = moving, .homed = !r->home_required, .pos = r->pos };
    if (!moving) {
        uint16_t raw;
        rig_magnet_t mag;
        if (r->io->enc_read(&raw, &mag) && mag == RIG_MAG_OK) run.raw = raw;
        else run.homed = false;
    }
    (void)r->io->save_run(&run);   /* a failed save: the next boot requires a home step */
}

/* Start a move from the current position. The caller checked the state,
 * the driver and the range. */
static rig_err_t begin_move_tol(rig_t *r, int32_t target, uint32_t interval_us, int32_t tol)
{
    /* The driver holds after the move, until `release` or a driver fault. */
    r->io->drv_hold(true);
    motion_profile_t prof = { .cruise_us   = interval_us,
                              .start_us    = r->cfg.start_us,
                              .accel_steps = r->cfg.accel_steps };
    rig_err_t err = r->io->motion_start(r->pos, target, &prof, r->cfg.hard_cap);
    if (err != RIG_OK) return err;
    r->io->enc_arm(tol);
    rig_unit_data_t *d = cur_ud(r);
    int8_t dir = target > r->pos ? 1 : (target < r->pos ? -1 : 0);
    if (d != NULL && dir != 0) {
        d->totals.starts++;
        if (d->last_dir != 0 && dir != d->last_dir) d->totals.reversals++;
        d->last_dir = dir;
    }
    r->loss_seen    = false;
    r->boot_checked = true;   /* a move replaces the stored run state */
    save_run_state(r, true);
    r->enabled          = true;
    r->state            = RIG_STATE_MOVING;
    r->move_from        = r->pos;
    r->move_target      = target;
    r->move_interval_us = interval_us;
    r->move_tol         = tol;
    r->stop_sent        = false;
    r->ol_reads         = 0;
    return RIG_OK;
}

static rig_err_t begin_move(rig_t *r, int32_t target, uint32_t interval_us)
{
    return begin_move_tol(r, target, interval_us, cur_tol(r));
}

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
    if (r->paused) {
        snprintf(msg, sizeof msg, "move: paused, %s", r->pause_why);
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

    if (is_up(c->steps) && r->limit_open) {
        reply(r, false, "move: the top limit switch is open, only a move down is permitted");
        return;
    }
    if (is_up(c->steps) && r->limit_fault) {
        reply(r, false, "move: limit fault, send continue (a move down is permitted)");
        return;
    }

    rig_err_t err = begin_move(r, (int32_t)target, c->interval_us);
    if (err != RIG_OK) {
        snprintf(msg, sizeof msg, "move: motion_start failed (0x%x)", (unsigned)err);
        reply(r, false, msg);
        return;
    }
    publish_status(r);
}

static void handle_stop(rig_t *r)
{
    if (r->state != RIG_STATE_MOVING) {
        reply(r, true, "stop: not moving");
        return;
    }
    bool homing = r->home != RIG_HOME_NONE;
    stop_move(r);
    reply(r, true, homing ? "stop: the motor decelerates, the home step stops"
                          : "stop: the motor decelerates");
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
    if (r->unit != unit) save_ud(r);   /* the summary of the old unit */
    r->unit = unit;
    r->home_required = true;
    save_run_state(r, false);   /* the stored position is not valid for the new unit */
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
    bool limit_cleared = false;
    if (r->limit_fault) {
        if (r->limit_open) {
            reply(r, false, "continue: the top limit switch is still open, move down first");
            return;
        }
        r->limit_fault = false;
        limit_cleared = true;
    }
    if (r->drv != RIG_DRV_FAULT) {
        reply(r, true, limit_cleared ? "continue: the limit fault is clear"
                                     : "continue: no fault");
        if (limit_cleared) publish_status(r);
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

static void handle_temp_cmd(rig_t *r, int32_t pause_c, int32_t resume_c)
{
    char msg[RIG_MSG_LEN];
    if (pause_c < RIG_TEMP_LIMIT_MIN_C || pause_c > RIG_TEMP_LIMIT_MAX_C ||
        resume_c < RIG_TEMP_LIMIT_MIN_C || resume_c >= pause_c) {
        snprintf(msg, sizeof msg, "temp: %d <= resume_c < pause_c <= %d",
                 RIG_TEMP_LIMIT_MIN_C, RIG_TEMP_LIMIT_MAX_C);
        reply(r, false, msg);
        return;
    }
    r->pause_c10  = (int16_t)(pause_c * 10);
    r->resume_c10 = (int16_t)(resume_c * 10);
    r->hot = false;      /* evaluate again with the new limits */
    eval_hot(r);
    snprintf(msg, sizeof msg, "temp: pause at %ld C, continue below %ld C (until the next reset)",
             (long)pause_c, (long)resume_c);
    reply(r, true, msg);
    update_pause(r);
}

/* ------------------------------------------------------------- home step */

static void home_end(rig_t *r, bool ok, const char *why)
{
    char msg[RIG_MSG_LEN];
    r->home = RIG_HOME_NONE;
    if (ok) {
        r->home_required = false;
        r->limit_fault   = false;   /* the switch is closed again */
        snprintf(msg, sizeof msg, "position 0 is where the switch closes, now at %ld",
                 (long)r->pos);
        publish_event(r, "home_done", msg);
    } else {
        publish_event(r, "home_failed", why);
        log_fault(r, RIG_FLT_HOME, r->pos);
    }
}

static void handle_home(rig_t *r)
{
    char msg[RIG_MSG_LEN];
    if (r->state != RIG_STATE_IDLE) {
        reply(r, false, "home: busy, a move is not complete");
        return;
    }
    if (r->unit == 0) {
        reply(r, false, "home: no unit, send unit 1 or unit 2");
        return;
    }
    if (r->drv == RIG_DRV_FAULT) {
        snprintf(msg, sizeof msg, "home: driver fault (%s), send continue", r->drv_msg);
        reply(r, false, msg);
        return;
    }
    if (r->drv != RIG_DRV_READY) {
        snprintf(msg, sizeof msg, "home: the driver is not ready (%s)", r->drv_msg);
        reply(r, false, msg);
        return;
    }
    if (r->paused) {
        snprintf(msg, sizeof msg, "home: paused, %s", r->pause_why);
        reply(r, false, msg);
        return;
    }
    r->home_abort    = false;
    r->home_hit      = false;
    r->home_closed   = false;
    r->home_required = true;   /* until the home step is complete */
    /* At the switch already: only the slow move down is necessary. */
    bool at_top = r->limit_open;
    int64_t target = at_top ? (int64_t)r->pos - RIG_UP * RIG_HOME_BACKOFF_MAX
                            : (int64_t)r->pos + RIG_UP * (int64_t)r->cfg.hard_cap;
    if (target < INT32_MIN || target > INT32_MAX) {
        reply(r, false, "home: the target is out of range");
        return;
    }
    rig_err_t err = begin_move(r, (int32_t)target,
                               at_top ? RIG_HOME_SLOW_US : RIG_HOME_LIFT_US);
    if (err != RIG_OK) {
        snprintf(msg, sizeof msg, "home: motion_start failed (0x%x)", (unsigned)err);
        reply(r, false, msg);
        return;
    }
    r->home = at_top ? RIG_HOME_BACKOFF : RIG_HOME_LIFT;
    reply(r, true, at_top ? "home: the switch is open, lowering until it closes"
                          : "home: lifting to the top limit switch");
    publish_status(r);
}

/* The next phase of the home step, after a move of the home step ended. */
static void home_next(rig_t *r)
{
    char msg[RIG_MSG_LEN];
    if (r->home_abort) {
        home_end(r, false, "the home step stopped (stop, fault or limit)");
        return;
    }
    switch (r->home) {
    case RIG_HOME_LIFT:
        if (!r->home_hit) {
            home_end(r, false, "the switch did not open in the lift");
            return;
        }
        if (!r->limit_open) {
            /* The switch closed again in the halt: it closes here. */
            r->home_closed = true;
            r->home_zero   = r->pos;
            break;   /* to BACKOFF below */
        }
        if (begin_move(r, r->pos - RIG_UP * RIG_HOME_BACKOFF_MAX, RIG_HOME_SLOW_US) != RIG_OK) {
            home_end(r, false, "motion_start failed");
            return;
        }
        r->home = RIG_HOME_BACKOFF;
        return;
    case RIG_HOME_BACKOFF:
        break;
    case RIG_HOME_MARGIN:
        home_end(r, true, "");
        return;
    case RIG_HOME_NONE:
        return;
    }

    /* BACKOFF ended. */
    if (!r->home_closed) {
        snprintf(msg, sizeof msg, "the switch did not close in %d steps down",
                 RIG_HOME_BACKOFF_MAX);
        home_end(r, false, msg);
        return;
    }
    r->pos -= r->home_zero;   /* the switch closes at position 0 */
    if (begin_move(r, r->pos - RIG_UP * RIG_HOME_MARGIN_STEPS, RIG_HOME_SLOW_US) != RIG_OK) {
        home_end(r, false, "motion_start failed");
        return;
    }
    r->home = RIG_HOME_MARGIN;
}

/* ------------------------------------------------------------ procedures */

/* The checks before a command that moves the rig. Replies and returns
 * false when the rig cannot start. */
static bool gate(rig_t *r, const char *name, bool need_home)
{
    char msg[RIG_MSG_LEN];
    msg[0] = '\0';
    if (r->state != RIG_STATE_IDLE)
        snprintf(msg, sizeof msg, "%s: busy, a move is not complete", name);
    else if (r->unit == 0)
        snprintf(msg, sizeof msg, "%s: no unit, send unit 1 or unit 2", name);
    else if (r->drv == RIG_DRV_FAULT)
        snprintf(msg, sizeof msg, "%s: driver fault (%s), send continue", name, r->drv_msg);
    else if (r->drv != RIG_DRV_READY)
        snprintf(msg, sizeof msg, "%s: the driver is not ready (%s)", name, r->drv_msg);
    else if (r->paused)
        snprintf(msg, sizeof msg, "%s: paused, %s", name, r->pause_why);
    else if (r->limit_fault)
        snprintf(msg, sizeof msg, "%s: limit fault, send continue", name);
    else if (need_home && r->home_required)
        snprintf(msg, sizeof msg, "%s: a home step is required, send home", name);
    if (msg[0] == '\0') return true;
    reply(r, false, msg);
    return false;
}

static void proc_fail(rig_t *r, const char *why)
{
    char name[RIG_NAME_LEN];
    snprintf(name, sizeof name, "%s_failed", proc_name(r->proc));
    r->proc = RIG_PROC_NONE;
    publish_event(r, name, why);
    log_fault(r, RIG_FLT_PROCEDURE, r->pos);
}

/* Start the first move of a procedure. */
static bool proc_begin(rig_t *r, rig_proc_t p, int32_t target, const char *name)
{
    char msg[RIG_MSG_LEN];
    int64_t dist = (int64_t)target - r->pos;
    if (dist == 0 || (dist < 0 ? -dist : dist) > r->cfg.hard_cap) {
        snprintf(msg, sizeof msg, "%s: the first move is out of range (%ld steps)",
                 name, (long)dist);
        reply(r, false, msg);
        return false;
    }
    r->proc       = p;
    r->proc_step  = 0;
    r->proc_abort = false;
    r->proc_start = r->pos;
    r->proc_max   = 0;
    memset(r->proc_peak, 0, sizeof r->proc_peak);
    rig_err_t err = begin_move_tol(r, target, RIG_PROC_US, RIG_PROC_TOL);
    if (err != RIG_OK) {
        r->proc = RIG_PROC_NONE;
        snprintf(msg, sizeof msg, "%s: motion_start failed (0x%x)", name, (unsigned)err);
        reply(r, false, msg);
        return false;
    }
    return true;
}

static void handle_baseline(rig_t *r)
{
    if (!gate(r, "baseline", true)) return;
    if (!proc_begin(r, RIG_PROC_BASELINE, r->pos - RIG_UP * RIG_BASE_SWING, "baseline")) return;
    reply(r, true, "baseline: 3 cycles of 2 revolutions down and up at 300 us");
    publish_status(r);
}

static void baseline_next(rig_t *r, int32_t peak)
{
    if (peak > r->proc_max) r->proc_max = peak;
    r->proc_step++;
    if (r->proc_step < 2 * RIG_BASE_CYCLES) {
        /* Odd: back up to the start. Even: down again. */
        int32_t target = (r->proc_step % 2) ? r->proc_start
                                            : r->proc_start - RIG_UP * RIG_BASE_SWING;
        if (begin_move_tol(r, target, RIG_PROC_US, RIG_PROC_TOL) != RIG_OK)
            proc_fail(r, "motion_start failed");
        return;
    }
    /* The tolerance is the largest normal difference plus 2 counts. */
    int32_t tol = r->proc_max + skip_counts_to_steps(2);
    if (tol < RIG_TOL_MIN) tol = RIG_TOL_MIN;
    if (tol > RIG_TOL_MAX) tol = RIG_TOL_MAX;
    r->proc = RIG_PROC_NONE;
    r->tol[r->unit - 1] = tol;
    (void)r->io->save_tolerance(r->unit, tol);
    rig_unit_data_t *d = cur_ud(r);
    d->has_baseline  = true;
    d->baseline_peak = r->proc_max;
    save_ud(r);
    /* A stall adds 32 microsteps to the difference. When the difference
     * is at -peak, the sum must still be more than the tolerance. */
    rig_record_t rec = { .topic = RIG_TOPIC_BASELINE, .unit = r->unit,
                         .baseline = { .cycles = RIG_BASE_CYCLES,
                                       .interval_us = RIG_PROC_US, .peak = r->proc_max,
                                       .tolerance = tol,
                                       .single_stall = RIG_STALL_STEPS - r->proc_max > tol } };
    pub(r, &rec, QOS_RESULT, false);
}

/* The depth of the pad, and RIG_PAD_EXTRA_MM more, in microsteps. */
static int32_t pad_steps(const rig_t *r)
{
    int64_t um = ((int64_t)r->pad_mm + RIG_PAD_EXTRA_MM) * 1000;
    return (int32_t)(um * SKIP_STEPS_PER_REV / RIG_CORD_UM_PER_REV);
}

static void handle_backlash(rig_t *r)
{
    if (!gate(r, "backlash", true)) return;
    if (!proc_begin(r, RIG_PROC_BACKLASH, -RIG_UP * pad_steps(r), "backlash")) return;
    reply(r, true, "backlash: lowering the load to the pad");
    publish_status(r);
}

/* The moves of the backlash procedure: 1 = the lowering, 2..7 = the
 * measurement moves (up, down, up, down, up, down), 8 = the lift. */
static void backlash_next(rig_t *r, int32_t peak)
{
    r->proc_step++;
    const int swings = 2 * RIG_BL_REPEATS;
    int s = r->proc_step;
    if (s >= 2 && s <= 1 + swings) r->proc_peak[s - 2] = peak;
    if (s <= swings) {
        /* The next measurement move. Each one starts with a reversal, so
         * its peak is the gap. No loss check: the gap is the measurement. */
        int dir = ((s - 1) % 2 == 0) ? RIG_UP : -RIG_UP;
        if (begin_move_tol(r, r->pos + dir * RIG_BL_SWING, RIG_BL_US, RIG_TOL_MAX) != RIG_OK)
            proc_fail(r, "motion_start failed");
        return;
    }
    if (s == 1 + swings) {
        if (begin_move_tol(r, r->proc_start, RIG_PROC_US, RIG_PROC_TOL) != RIG_OK)
            proc_fail(r, "motion_start failed");
        return;
    }

    /* The lift ended: the result. */
    rig_unit_data_t *d = cur_ud(r);
    const int32_t two = skip_counts_to_steps(2);
    rig_record_t rec = { .topic = RIG_TOPIC_BACKLASH, .unit = r->unit,
                         .backlash = { .pad_mm = r->pad_mm } };
    int32_t lo = INT32_MAX, hi = INT32_MIN, sum = 0;
    for (int i = 0; i < RIG_BL_REPEATS; i++) {
        int32_t v = (r->proc_peak[2 * i] + r->proc_peak[2 * i + 1] + 1) / 2;
        rec.backlash.value[i] = v;
        sum += v;
        if (v < lo) lo = v;
        if (v > hi) hi = v;
    }
    for (int i = 0; i < swings; i++) {
        if (r->proc_peak[i] >= RIG_BL_SWING - two) rec.backlash.saturated = true;
    }
    rec.backlash.mean    = (sum + RIG_BL_REPEATS / 2) / RIG_BL_REPEATS;
    rec.backlash.spread  = hi - lo;
    rec.backlash.load_on = rec.backlash.mean < two;
    if (!d->has_backlash && !rec.backlash.load_on && !rec.backlash.saturated) {
        d->has_backlash  = true;
        d->backlash_base = rec.backlash.mean;
    }
    rec.backlash.baseline = d->has_backlash ? d->backlash_base : 0;
    if (d->backlash_base > 0)
        rec.backlash.ratio_pct = (int32_t)(((int64_t)rec.backlash.mean * 100 + d->backlash_base / 2)
                                           / d->backlash_base);
    r->proc = RIG_PROC_NONE;
    save_ud(r);
    pub(r, &rec, QOS_RESULT, false);
}

/* The next move of a procedure, after a move of the procedure ended. */
static void proc_next(rig_t *r)
{
    if (r->proc_abort) {
        proc_fail(r, "the procedure stopped (stop, fault, loss or limit)");
        return;
    }
    int32_t peak = r->io->enc_peak();
    if (peak < 0) {
        proc_fail(r, "no angle from the AS5600 in the move");
        return;
    }
    if (r->proc == RIG_PROC_BASELINE) baseline_next(r, peak);
    else if (r->proc == RIG_PROC_BACKLASH) backlash_next(r, peak);
}

static void handle_weight(rig_t *r, int32_t grams)
{
    char msg[RIG_MSG_LEN];
    if (grams < 0 || grams > RIG_WEIGHT_MAX_G) {
        snprintf(msg, sizeof msg, "weight: 0 to %d kg", RIG_WEIGHT_MAX_G / 1000);
        reply(r, false, msg);
        return;
    }
    rig_err_t err = r->io->save_weight(grams);
    if (err != RIG_OK) {
        snprintf(msg, sizeof msg, "weight: NVS save failed (0x%x), no change", (unsigned)err);
        reply(r, false, msg);
        return;
    }
    r->weight_g = grams;
    snprintf(msg, sizeof msg, "weight: %ld g, each record carries it", (long)grams);
    reply(r, true, msg);
    publish_status(r);
}

static void handle_pad(rig_t *r, int32_t mm)
{
    char msg[RIG_MSG_LEN];
    if (mm < RIG_PAD_MIN_MM || mm > RIG_PAD_MAX_MM) {
        snprintf(msg, sizeof msg, "pad: %d to %d mm", RIG_PAD_MIN_MM, RIG_PAD_MAX_MM);
        reply(r, false, msg);
        return;
    }
    rig_err_t err = r->io->save_pad(mm);
    if (err != RIG_OK) {
        snprintf(msg, sizeof msg, "pad: NVS save failed (0x%x), no change", (unsigned)err);
        reply(r, false, msg);
        return;
    }
    r->pad_mm = mm;
    snprintf(msg, sizeof msg, "pad: %ld mm below position 0", (long)mm);
    reply(r, true, msg);
}

static void handle_summary(rig_t *r)
{
    char msg[RIG_MSG_LEN];
    const rig_unit_data_t *d = cur_ud(r);
    if (d == NULL) {
        reply(r, false, "summary: no unit, send unit 1 or unit 2");
        return;
    }
    int parts = (d->log_count + RIG_SUMMARY_PART - 1) / RIG_SUMMARY_PART;
    if (parts == 0) parts = 1;
    int first = (d->log_next + RIG_FAULT_LOG - d->log_count) % RIG_FAULT_LOG;   /* the oldest */
    for (int p = 0; p < parts; p++) {
        rig_record_t rec = { .topic = RIG_TOPIC_SUMMARY, .unit = r->unit,
                             .summary = { .part = (uint8_t)(p + 1), .parts = (uint8_t)parts,
                                          .totals = d->totals } };
        for (int i = 0; i < RIG_SUMMARY_PART; i++) {
            int k = p * RIG_SUMMARY_PART + i;
            if (k >= d->log_count) break;
            rec.summary.log[rec.summary.n++] = d->log[(first + k) % RIG_FAULT_LOG];
        }
        pub(r, &rec, QOS_RESULT, false);
    }
    snprintf(msg, sizeof msg, "summary: unit %u, %d part(s), %u fault(s) in the log",
             (unsigned)r->unit, parts, (unsigned)d->log_count);
    reply(r, true, msg);
}

static void handle_limit(rig_t *r, bool open)
{
    r->limit_open = open;
    bool moving = r->state == RIG_STATE_MOVING;
    if (open) {
        if (r->home == RIG_HOME_LIFT && !r->home_abort) {
            /* The home step found the switch. */
            r->home_hit = true;
            halt_move(r);
        } else if (r->home == RIG_HOME_BACKOFF && !r->home_abort) {
            /* The switch is open at the start of this phase. */
        } else {
            /* The top limit, or a broken wire: stop at once and hold. */
            if (r->home != RIG_HOME_NONE) r->home_abort = true;
            if (r->proc != RIG_PROC_NONE) r->proc_abort = true;
            if (moving) halt_move(r);
            r->limit_fault = true;
            publish_event(r, "limit_fault", "the top limit switch opened, or its wire broke");
            log_fault(r, RIG_FLT_LIMIT, moving ? r->io->motion_steps() : r->pos);
        }
    } else if (r->home == RIG_HOME_BACKOFF && moving && !r->home_abort && !r->home_closed) {
        r->home_closed = true;
        r->home_zero   = r->io->motion_steps();
        halt_move(r);
    }
    publish_status(r);
}

static void handle_motion_done(rig_t *r, int32_t steps, bool completed)
{
    /* Only a move that rig_ctl started can end. Ignore an item that
     * comes when no move is in progress. */
    if (r->state != RIG_STATE_MOVING) return;
    r->io->enc_disarm();
    r->pos   = steps;
    r->state = RIG_STATE_IDLE;
    /* drv_hold(false) during the move (a fault) disabled the driver at the
     * end of the move. */
    if (r->drv == RIG_DRV_FAULT) r->enabled = false;
    rig_record_t rec = { .topic = RIG_TOPIC_MOVE, .unit = r->unit,
                         .move = { .from = r->move_from, .target = r->move_target,
                                   .end = steps, .interval_us = r->move_interval_us,
                                   .completed = completed,
                                   .temp_valid = r->temp_valid,
                                   .temp_c10 = r->temp_c10 } };
    pub(r, &rec, QOS_MOVE, false);
    rig_unit_data_t *d = cur_ud(r);
    if (d != NULL) {
        int64_t moved = (int64_t)steps - r->move_from;
        d->totals.steps += (uint64_t)(moved < 0 ? -moved : moved);
        if (d->totals.run_s - r->ud_saved_run_s[r->unit - 1] >= RIG_SUM_SAVE_S) save_ud(r);
    }
    if (r->home != RIG_HOME_NONE) home_next(r);
    else if (r->proc != RIG_PROC_NONE) proc_next(r);
    if (r->state == RIG_STATE_IDLE) save_run_state(r, false);
    publish_status(r);
}

/* ------------------------------------------------------------ lost steps */

static void handle_loss(rig_t *r, int32_t diff, int32_t steps, uint16_t raw)
{
    if (r->state != RIG_STATE_MOVING || r->loss_seen) return;
    r->loss_seen = true;
    halt_move(r);                    /* stop at once and hold */
    r->home_required = true;         /* the step count is wrong by the loss */
    if (r->home != RIG_HOME_NONE) r->home_abort = true;
    if (r->proc != RIG_PROC_NONE) r->proc_abort = true;
    rig_record_t rec = { .topic = RIG_TOPIC_LOSS, .unit = r->unit,
                         .loss = { .position = steps, .from = r->move_from,
                                   .target = r->move_target,
                                   .interval_us = r->move_interval_us,
                                   .loss = diff, .angle = raw,
                                   .tolerance = r->move_tol } };
    pub(r, &rec, QOS_LOSS, false);
    log_fault(r, RIG_FLT_LOSS, diff);
    publish_status(r);
}

static void handle_tolerance(rig_t *r, int32_t tol)
{
    char msg[RIG_MSG_LEN];
    if (r->unit == 0) {
        reply(r, false, "tolerance: no unit, send unit 1 or unit 2");
        return;
    }
    if (tol < RIG_TOL_MIN || tol > RIG_TOL_MAX) {
        snprintf(msg, sizeof msg, "tolerance: %d..%d microsteps", RIG_TOL_MIN, RIG_TOL_MAX);
        reply(r, false, msg);
        return;
    }
    rig_err_t err = r->io->save_tolerance(r->unit, tol);
    if (err != RIG_OK) {
        snprintf(msg, sizeof msg, "tolerance: NVS save failed (0x%x), no change", (unsigned)err);
        reply(r, false, msg);
        return;
    }
    r->tol[r->unit - 1] = tol;
    snprintf(msg, sizeof msg, "tolerance: %ld microsteps for unit %u (from the next move)",
             (long)tol, (unsigned)r->unit);
    reply(r, true, msg);
    publish_status(r);
}

/* At boot: compare the angle with the run state in NVS, when the first
 * angle is available. */
static void boot_check(rig_t *r)
{
    char msg[RIG_MSG_LEN];
    if (r->boot_checked) return;
    if (!r->run_valid || !r->run.homed) {
        r->boot_checked = true;      /* no known position: a home step is required */
        return;
    }
    if (r->run.moving) {
        r->boot_checked = true;
        publish_event(r, "interrupted_run", "a move did not end (power loss or reset)");
        log_fault(r, RIG_FLT_INTERRUPTED, 0);
        return;
    }
    uint16_t raw;
    rig_magnet_t mag;
    if (!r->io->enc_read(&raw, &mag) || mag != RIG_MAG_OK) return;   /* try at the next tick */
    r->boot_checked = true;
    int32_t moved = skip_counts_to_steps(skip_wrap_delta(r->run.raw, raw));
    if ((moved < 0 ? -moved : moved) > cur_tol(r)) {
        snprintf(msg, sizeof msg, "the output turned %ld microsteps while off",
                 (long)moved);
        publish_event(r, "interrupted_run", msg);
        log_fault(r, RIG_FLT_INTERRUPTED, moved);
        return;
    }
    r->pos = r->run.pos;
    r->home_required = false;
    snprintf(msg, sizeof msg, "position %ld from NVS, the angle agrees", (long)r->pos);
    publish_event(r, "run_restored", msg);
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
    /* The position after a boot is not known. The home step sets it. The
     * limit adapter sends the state of the switch after the boot. */
    r->home_required = true;
    for (int i = 0; i < RIG_UNIT_COUNT; i++)
        r->tol[i] = cfg->tolerance[i] > 0 ? cfg->tolerance[i] : RIG_TOL_DEFAULT;
    r->run_valid     = cfg->run_valid;
    r->run           = cfg->run;
    r->pause_c10     = RIG_TEMP_PAUSE_C10;
    r->resume_c10    = RIG_TEMP_RESUME_C10;
    r->weight_g      = cfg->weight_g;
    r->pad_mm        = cfg->pad_mm > 0 ? cfg->pad_mm : RIG_PAD_DEFAULT_MM;
    for (int i = 0; i < RIG_UNIT_COUNT; i++) {
        r->ud[i] = cfg->data[i];
        r->ud_saved_run_s[i] = r->ud[i].totals.run_s;
    }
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
        case RIG_CMD_HOME:     handle_home(r);                 break;
        case RIG_CMD_TEMP:
            handle_temp_cmd(r, ev->cmd.pause_c, ev->cmd.resume_c);
            break;
        case RIG_CMD_TOLERANCE:
            handle_tolerance(r, ev->cmd.steps);
            break;
        case RIG_CMD_WEIGHT:   handle_weight(r, ev->cmd.steps); break;
        case RIG_CMD_PAD:      handle_pad(r, ev->cmd.steps);    break;
        case RIG_CMD_BASELINE: handle_baseline(r);              break;
        case RIG_CMD_BACKLASH: handle_backlash(r);              break;
        case RIG_CMD_SUMMARY:  handle_summary(r);               break;
        }
        break;
    case RIG_EVT_BAD_CMD:
        reply(r, false, ev->error);
        break;
    case RIG_EVT_MOTION_DONE:
        handle_motion_done(r, ev->done.steps, ev->done.completed);
        break;
    case RIG_EVT_TICK:
        if (r->state == RIG_STATE_MOVING && cur_ud(r) != NULL) cur_ud(r)->totals.run_s++;
        handle_tick(r);
        temp_tick(r);
        boot_check(r);
        break;
    case RIG_EVT_TEMP:
        handle_temp(r, ev->temp.valid, ev->temp.c10);
        break;
    case RIG_EVT_LOSS:
        handle_loss(r, ev->loss.diff, ev->loss.steps, ev->loss.raw);
        break;
    case RIG_EVT_LIMIT:
        handle_limit(r, ev->limit.open);
        break;
    }
}
