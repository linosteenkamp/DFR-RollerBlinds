#ifndef FAKE_RIG_PORTS_H
#define FAKE_RIG_PORTS_H

/* A fake for rig_ports_t that records the calls. Each port call adds one
 * record, in sequence, so that a test can check what occurred and in
 * which sequence. Prior art: test/test_ctl/fake_ports.h. */

#include <string.h>
#include "rig_ctl.h"
#include "tmc2209.h"

typedef enum {
    F_MOTION_START, F_MOTION_STOP, F_MOTION_HALT, F_PUBLISH, F_DRV_WRITE, F_DRV_HOLD,
    F_SAVE_UNIT, F_SAVE_TOL, F_SAVE_RUN, F_ENC_ARM, F_ENC_DISARM,
    F_SAVE_WEIGHT, F_SAVE_PAD, F_SAVE_UD,
    F__COUNT
} fcall_t;

typedef struct {
    fcall_t      what;
    int32_t      from, to;       /* F_MOTION_START */
    motion_profile_t prof;       /* F_MOTION_START */
    int32_t      hard_cap;       /* F_MOTION_START */
    rig_record_t rec;            /* F_PUBLISH */
    uint8_t      qos;            /* F_PUBLISH */
    bool         retain;         /* F_PUBLISH */
    uint8_t      reg;            /* F_DRV_WRITE */
    uint32_t     value;          /* F_DRV_WRITE */
    bool         hold;           /* F_DRV_HOLD */
    uint8_t      unit;           /* F_SAVE_UNIT, F_SAVE_TOL */
    int32_t      tol;            /* F_SAVE_TOL, F_ENC_ARM */
    rig_run_t    run;            /* F_SAVE_RUN */
    int32_t      num;            /* F_SAVE_WEIGHT (g), F_SAVE_PAD (mm) */
    rig_unit_data_t ud;          /* F_SAVE_UD (with .unit) */
} frec_t;

static struct {
    frec_t    rec[256];
    int       n;
    int32_t   steps;          /* what motion_steps() returns */
    rig_err_t start_err;      /* what motion_start() returns */
    bool      publish_ok;     /* what publish() returns */
    /* A model of the TMC2209 registers. A write sets the register and
     * increases IFCNT. A write of GSTAT clears the bits that are 1. */
    uint32_t  regs[128];
    bool      no_reply;       /* each read fails (no VM) */
    bool      lose_writes;    /* the writes have no effect (no IFCNT count) */
    uint32_t  gconf_xor;      /* changes the GCONF value that a read returns */
    rig_err_t save_err;       /* what save_unit() returns */
    bool      hold;           /* the last drv_hold() value */
    bool      enc_ok;         /* what enc_read() returns */
    uint16_t  enc_raw;
    rig_magnet_t enc_mag;
    int32_t   peak;           /* what enc_peak() returns */
    uint32_t  now;            /* what now_s() returns */
} F;

static inline frec_t *f_add(fcall_t w)
{
    static frec_t sink;
    if (F.n >= (int)(sizeof F.rec / sizeof F.rec[0])) return &sink;
    frec_t *r = &F.rec[F.n++];
    memset(r, 0, sizeof *r);
    r->what = w;
    return r;
}

static inline int f_count(fcall_t w)
{
    int n = 0;
    for (int i = 0; i < F.n; i++) if (F.rec[i].what == w) n++;
    return n;
}

/* The number of publish calls on a topic. */
static inline int f_count_topic(rig_topic_t t)
{
    int n = 0;
    for (int i = 0; i < F.n; i++) {
        if (F.rec[i].what == F_PUBLISH && F.rec[i].rec.topic == t) n++;
    }
    return n;
}

/* The last record of w, or NULL. */
static inline const frec_t *f_last(fcall_t w)
{
    for (int i = F.n - 1; i >= 0; i--) if (F.rec[i].what == w) return &F.rec[i];
    return NULL;
}

/* The last publish call on a topic, or NULL. */
static inline const frec_t *f_last_topic(rig_topic_t t)
{
    for (int i = F.n - 1; i >= 0; i--) {
        if (F.rec[i].what == F_PUBLISH && F.rec[i].rec.topic == t) return &F.rec[i];
    }
    return NULL;
}

static rig_err_t p_motion_start(int32_t from, int32_t to,
                                const motion_profile_t *prof, int32_t hard_cap)
{
    frec_t *r = f_add(F_MOTION_START);
    r->from = from;
    r->to = to;
    r->prof = *prof;
    r->hard_cap = hard_cap;
    return F.start_err;
}

static void p_motion_stop(void) { f_add(F_MOTION_STOP); }

static void p_motion_halt(void) { f_add(F_MOTION_HALT); }

static int32_t p_motion_steps(void) { return F.steps; }

static bool p_publish(const rig_record_t *rec, uint8_t qos, bool retain)
{
    frec_t *r = f_add(F_PUBLISH);
    r->rec = *rec;
    r->qos = qos;
    r->retain = retain;
    return F.publish_ok;
}

static rig_err_t p_drv_write(uint8_t reg, uint32_t value)
{
    frec_t *r = f_add(F_DRV_WRITE);
    r->reg = reg;
    r->value = value;
    if (F.no_reply) return 0x108;   /* ESP_ERR_INVALID_RESPONSE: no echo */
    if (F.lose_writes) return RIG_OK;
    if (reg == TMC_REG_GSTAT) F.regs[reg] &= ~value;
    else                      F.regs[reg & 0x7F] = value;
    F.regs[TMC_REG_IFCNT] = (F.regs[TMC_REG_IFCNT] + 1) & 0xFF;
    return RIG_OK;
}

static rig_err_t p_drv_read(uint8_t reg, uint32_t *value)
{
    if (F.no_reply) return 0x107;   /* ESP_ERR_TIMEOUT */
    *value = F.regs[reg & 0x7F];
    if (reg == TMC_REG_GCONF) *value ^= F.gconf_xor;
    return RIG_OK;
}

static void p_drv_hold(bool hold)
{
    f_add(F_DRV_HOLD)->hold = hold;
    F.hold = hold;
}

static rig_err_t p_save_unit(uint8_t unit)
{
    f_add(F_SAVE_UNIT)->unit = unit;
    return F.save_err;
}

static rig_err_t p_save_tolerance(uint8_t unit, int32_t tol)
{
    frec_t *r = f_add(F_SAVE_TOL);
    r->unit = unit;
    r->tol = tol;
    return F.save_err;
}

static rig_err_t p_save_run(const rig_run_t *run)
{
    f_add(F_SAVE_RUN)->run = *run;
    return RIG_OK;
}

static void p_enc_arm(int32_t tol) { f_add(F_ENC_ARM)->tol = tol; }

static void p_enc_disarm(void) { f_add(F_ENC_DISARM); }

static bool p_enc_read(uint16_t *raw, rig_magnet_t *mag)
{
    *raw = F.enc_raw;
    *mag = F.enc_mag;
    return F.enc_ok;
}

static int32_t p_enc_peak(void) { return F.peak; }

static uint32_t p_now_s(void) { return F.now; }

static rig_err_t p_save_weight(int32_t g)
{
    f_add(F_SAVE_WEIGHT)->num = g;
    return F.save_err;
}

static rig_err_t p_save_pad(int32_t mm)
{
    f_add(F_SAVE_PAD)->num = mm;
    return F.save_err;
}

static rig_err_t p_save_unit_data(uint8_t unit, const rig_unit_data_t *d)
{
    frec_t *r = f_add(F_SAVE_UD);
    r->unit = unit;
    r->ud = *d;
    return F.save_err;
}

static const rig_ports_t FAKE_PORTS = {
    .motion_start = p_motion_start,
    .motion_stop  = p_motion_stop,
    .motion_halt  = p_motion_halt,
    .motion_steps = p_motion_steps,
    .publish      = p_publish,
    .drv_write    = p_drv_write,
    .drv_read     = p_drv_read,
    .drv_hold     = p_drv_hold,
    .save_unit    = p_save_unit,
    .save_tolerance = p_save_tolerance,
    .save_run     = p_save_run,
    .enc_arm      = p_enc_arm,
    .enc_disarm   = p_enc_disarm,
    .enc_read     = p_enc_read,
    .enc_peak     = p_enc_peak,
    .now_s        = p_now_s,
    .save_weight  = p_save_weight,
    .save_pad     = p_save_pad,
    .save_unit_data = p_save_unit_data,
};

/* The last value written to a register, or 0xDEADBEEF. */
static inline uint32_t f_last_write(uint8_t reg)
{
    for (int i = F.n - 1; i >= 0; i--) {
        if (F.rec[i].what == F_DRV_WRITE && F.rec[i].reg == reg) return F.rec[i].value;
    }
    return 0xDEADBEEFu;
}

/* The last event with this name, or NULL. */
static inline const frec_t *f_last_event(const char *name)
{
    for (int i = F.n - 1; i >= 0; i--) {
        if (F.rec[i].what == F_PUBLISH && F.rec[i].rec.topic == RIG_TOPIC_EVENT &&
            strcmp(F.rec[i].rec.event.name, name) == 0) return &F.rec[i];
    }
    return NULL;
}

static inline void fake_reset(void)
{
    memset(&F, 0, sizeof F);
    F.publish_ok = true;
    F.enc_ok  = true;
    F.enc_raw = 1000;
    F.enc_mag = RIG_MAG_OK;
    F.regs[TMC_REG_CHOPCONF] = 0x10010053u | TMC_CHOPCONF_VSENSE;   /* a module value */
    F.regs[TMC_REG_GSTAT] = TMC_GSTAT_RESET;   /* as after a power-on */
}

#endif /* FAKE_RIG_PORTS_H */
