#ifndef RIG_RECORD_H
#define RIG_RECORD_H

/* The records that rig_ctl publishes, and their text form (pure). rig_ctl
 * fills a rig_record_t. The publish adapter makes the topic and the JSON
 * with the functions below. The serial console prints them, and
 * the MQTT adapter sends them. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "rig_event.h"

typedef enum {
    RIG_STATE_IDLE,
    RIG_STATE_MOVING,
} rig_state_t;

/* The state of the TMC2209, as rig_ctl knows it. */
typedef enum {
    RIG_DRV_DOWN,    /* not configured: no unit, no reply, or a reset */
    RIG_DRV_READY,   /* the registers were written and read back */
    RIG_DRV_FAULT,   /* a driver fault disabled the driver; `continue` clears it */
} rig_drv_t;

/* The state of the AS5600 magnet (the STATUS register). */
typedef enum {
    RIG_MAG_NO_REPLY,  /* no I²C reply */
    RIG_MAG_NONE,      /* MD = 0: no magnet */
    RIG_MAG_WEAK,      /* ML = 1: too far */
    RIG_MAG_STRONG,    /* MH = 1: too near */
    RIG_MAG_OK,
} rig_magnet_t;

/* One topic for each record type. The topics of a unit have the unit
 * number in them, for example rig/1/move. */
typedef enum {
    RIG_TOPIC_MOVE,    /* rig/<unit>/move: the end of each move */
    RIG_TOPIC_EVENT,   /* rig/<unit>/event: each fault or restart */
    RIG_TOPIC_STATUS,  /* rig/status: each change of state, and `status` */
    RIG_TOPIC_REPLY,   /* rig/reply: the answer to a command */
    RIG_TOPIC_LOSS,    /* rig/<unit>/loss: a lost step */
    RIG_TOPIC_BASELINE,/* rig/<unit>/baseline: the result of a baseline step */
    RIG_TOPIC_BACKLASH,/* rig/<unit>/backlash: the result of a backlash measurement */
    RIG_TOPIC_SUMMARY, /* rig/<unit>/summary: the totals and the fault log, in parts */
} rig_topic_t;

#define RIG_NAME_LEN 24

/* The kinds of fault in the fault log of a unit. */
typedef enum {
    RIG_FLT_NONE,
    RIG_FLT_LOSS,         /* value: the loss in microsteps */
    RIG_FLT_DRIVER,       /* driver_fault; value: DRV_STATUS */
    RIG_FLT_DRIVER_DOWN,  /* driver_down; value: 0 */
    RIG_FLT_LIMIT,        /* limit_fault; value: the position */
    RIG_FLT_INTERRUPTED,  /* interrupted_run; value: the turn while off, or 0 */
    RIG_FLT_HOME,         /* home_failed; value: the position */
    RIG_FLT_PROCEDURE,    /* baseline_failed or backlash_failed; value: the position */
} rig_fault_kind_t;

/* One entry of the fault log. */
typedef struct {
    uint32_t time;    /* UTC seconds (SNTP); 0 = the clock was not set */
    int32_t  value;
    uint8_t  kind;    /* rig_fault_kind_t */
} rig_fault_t;

/* The totals of a unit, in the status and in each summary part. */
typedef struct {
    uint32_t starts;       /* moves started */
    uint32_t reversals;    /* moves in the other direction from the move before */
    uint32_t cycles;       /* wear-test cycles (ticket #40) */
    uint32_t faults;       /* entries added to the fault log */
    uint32_t run_s;        /* seconds with the motor in motion */
    uint64_t steps;        /* microsteps moved, the sum of |end - from| */
} rig_totals_t;

#define RIG_SUMMARY_PART 8   /* fault log entries in one summary record */

typedef struct {
    rig_topic_t topic;
    uint8_t     unit;              /* for the topics of a unit; 0 = no unit */
    int32_t     weight_g;          /* the load that the operator set; all records except reply */
    union {
        struct {
            int32_t  from;         /* the absolute start position */
            int32_t  target;       /* the absolute target position */
            int32_t  end;          /* the absolute final position */
            uint32_t interval_us;  /* the step interval at cruise */
            bool     completed;    /* false = stopped before the target */
            bool     temp_valid;   /* false = no temperature: JSON null */
            int16_t  temp_c10;     /* the motor case at the end, in 0.1 °C */
        } move;
        struct {
            rig_state_t state;
            int32_t     position;  /* the absolute position, in microsteps */
            char        motor[RIG_NAME_LEN];  /* the motor of the unit, "" = no unit */
            rig_drv_t   driver;
            bool        enabled;        /* the driver is enabled (it holds at idle) */
            bool        spread;         /* SpreadCycle; false = StealthChop2 */
            bool        home_required;  /* a home step is necessary before a test */
            uint32_t    drv_status;     /* the last DRV_STATUS that was read */
            uint32_t    sg_result;      /* the last SG_RESULT that was read */
            bool        limit_open;     /* the top limit switch is open now */
            bool        limit_fault;    /* the switch opened; `continue` clears it */
            bool        homing;         /* a home step is in progress */
            bool        temp_valid;     /* false = no temperature: JSON null */
            int16_t     temp_c10;       /* the motor case, in 0.1 °C */
            bool        paused;         /* temperature or otpw: no new move */
            int16_t     angle;          /* the AS5600 angle 0..4095; -1 = no reading */
            rig_magnet_t magnet;
            int32_t     tolerance;      /* the loss limit, in microsteps */
            bool        baseline_required; /* the unit has no baseline step */
            const char *procedure;      /* "none", "baseline" or "backlash" */
            rig_totals_t totals;
        } status;
        struct {
            int32_t  position;     /* the step count at the loss */
            int32_t  from;         /* the move */
            int32_t  target;
            uint32_t interval_us;
            int32_t  loss;         /* microsteps: + = ahead, - = behind */
            uint16_t angle;        /* the AS5600 angle at the loss */
            int32_t  tolerance;
        } loss;
        struct {
            char     name[RIG_NAME_LEN];   /* for example "driver_fault" */
            uint32_t drv_status;
            char     text[RIG_MSG_LEN];
        } event;
        struct {
            bool ok;               /* false = the command was rejected */
            char text[RIG_MSG_LEN];
        } reply;
        struct {
            uint8_t  cycles;
            uint32_t interval_us;
            int32_t  peak;         /* the largest normal difference, microsteps */
            int32_t  tolerance;    /* the new tolerance, microsteps */
            bool     single_stall; /* one motor stall (32 microsteps) is always found */
        } baseline;
        struct {
            int32_t  value[3];     /* microsteps, one for each repeat */
            int32_t  mean;
            int32_t  spread;       /* the largest value less the smallest */
            int32_t  baseline;     /* the first measurement of the unit */
            int32_t  ratio_pct;    /* mean / baseline, in percent */
            int32_t  pad_mm;       /* the depth of the pad below position 0 */
            bool     load_on;      /* the mean is very small: the load can still hang */
            bool     saturated;    /* a value reached the swing: the backlash can be larger */
        } backlash;
        struct {
            uint8_t      part;     /* 1..parts */
            uint8_t      parts;
            rig_totals_t totals;
            uint8_t      n;        /* the entries in this part */
            rig_fault_t  log[RIG_SUMMARY_PART];   /* the oldest first */
        } summary;
    };
} rig_record_t;

/* Write the topic, for example "rig/1/move" or "rig/status", into buf
 * (NUL-terminated). Returns the length, or -1 when buf is too small. */
int rig_record_topic(const rig_record_t *rec, char *buf, size_t len);

/* The driver state text, for example "ready". */
const char *rig_drv_name(rig_drv_t drv);

/* The magnet text, for example "ok". */
const char *rig_magnet_name(rig_magnet_t m);

/* The fault kind text, for example "loss". */
const char *rig_fault_name(uint8_t kind);

/* The state text, for example "idle". */
const char *rig_state_name(rig_state_t state);

/* Write the record as one JSON object into buf (NUL-terminated). Returns
 * the length, or -1 when buf is too small. */
int rig_record_json(const rig_record_t *rec, char *buf, size_t len);

#endif /* RIG_RECORD_H */
