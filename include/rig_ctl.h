#ifndef RIG_CTL_H
#define RIG_CTL_H

/* The dispatcher core of the test rig. All the decisions of the rig occur
 * here, one rig_event_t at a time. Pure C with no ESP-IDF headers, so that
 * it runs in the host tests. All side effects go through rig_ports_t.
 * rig_main.c connects the ports to the real modules. The tests connect
 * them to a fake that records the calls.
 *
 * Concurrency: only the dispatcher task calls rig_handle(). rig_ctl calls
 * only its ports and pure modules. */

#include <stdbool.h>
#include <stdint.h>
#include "motion_profile.h"
#include "rig_event.h"
#include "rig_record.h"

/* The state of the last move, in NVS, for the interrupted-run check at
 * boot. */
typedef struct {
    bool     moving;   /* a move started and did not end */
    bool     homed;    /* the position was known (no home step required) */
    int32_t  pos;      /* the position at the end of the move */
    uint16_t raw;      /* the AS5600 angle at the end of the move */
} rig_run_t;

typedef int rig_err_t;   /* 0 = OK; carries esp_err_t values unchanged */
#define RIG_OK 0

typedef struct {
    /* motion */
    rig_err_t (*motion_start)(int32_t from_steps, int32_t to_steps,
                              const motion_profile_t *prof, int32_t hard_cap);
    void      (*motion_stop)(void);    /* decelerate, then stop */
    void      (*motion_halt)(void);    /* stop at the next step, no ramp */
    int32_t   (*motion_steps)(void);   /* the live position */
    /* publish: the adapter must not block. It returns false when it did
     * not send the record. rig_ctl does not change a decision for that. */
    bool (*publish)(const rig_record_t *rec, uint8_t qos, bool retain);
    /* driver: the TMC2209 UART (address 0). Each call blocks for a few ms. */
    rig_err_t (*drv_write)(uint8_t reg, uint32_t value);
    rig_err_t (*drv_read)(uint8_t reg, uint32_t *value);
    /* hold at idle (motion_set_hold_at_idle). false disables the driver
     * now when idle, or at the end of the move. true enables the driver
     * at the next move, and keeps it enabled after the move. */
    void (*drv_hold)(bool hold);
    /* storage */
    rig_err_t (*save_unit)(uint8_t unit);
    rig_err_t (*save_tolerance)(uint8_t unit, int32_t tolerance);
    rig_err_t (*save_run)(const rig_run_t *run);
    /* encoder: the AS5600 sampler. enc_arm starts the lost-step check at
     * its next sample (the offset is set there). enc_disarm stops it.
     * enc_read gives the last angle; false = no reading. None blocks. */
    void (*enc_arm)(int32_t tolerance);
    void (*enc_disarm)(void);
    bool (*enc_read)(uint16_t *raw, rig_magnet_t *magnet);
} rig_ports_t;

typedef struct {
    uint32_t start_us;         /* the interval of the first and last step */
    int32_t  accel_steps;      /* the ramp length, as on the blind */
    uint32_t min_interval_us;  /* the fastest interval that `move` accepts */
    uint32_t max_interval_us;  /* the slowest interval that `move` accepts */
    int32_t  hard_cap;         /* the longest move that `move` accepts */
    uint8_t  unit;             /* the installed unit from NVS; 0 = not set */
    int32_t  tolerance[2];     /* from NVS, for each unit; 0 = RIG_TOL_DEFAULT */
    bool     run_valid;        /* NVS has a run state */
    rig_run_t run;             /* the run state from NVS */
} rig_config_t;

/* The driver settings of the test rig (spec, "Driver settings"). */
#define RIG_IHOLD        16
#define RIG_IHOLDDELAY   6     /* about 0.13 s for each current step: gradual */
#define RIG_UNIT_COUNT   2
/* Open load (ola, olb) is a fault only in slow motion. The datasheet
 * says that the flags can be false at standstill and in fast motion. */
#define RIG_OL_MIN_INTERVAL_US 300
#define RIG_OL_READS     2     /* the number of reads in sequence with the flag */
#define RIG_READ_FAILS   3     /* the number of failed reads in sequence: driver down */

/* The home step (spec, "Procedures"). + is up, to the top limit switch. */
#define RIG_UP               1
#define RIG_HOME_LIFT_US     300     /* the lift to the switch */
#define RIG_HOME_SLOW_US     1000    /* the slow move down, until the switch closes */
#define RIG_HOME_BACKOFF_MAX 24000   /* one output revolution: the switch must close in it */
#define RIG_HOME_MARGIN_STEPS 2400    /* the move down after the switch closed */

/* The temperature pause (spec, "Stop conditions"), in 0.1 °C. `temp`
 * changes the limits until the next reset. */
#define RIG_TEMP_PAUSE_C10   650   /* pause at or above 65 °C */
#define RIG_TEMP_RESUME_C10  550   /* continue below 55 °C */
#define RIG_TEMP_TIMEOUT_S   10    /* no valid read for this time: pause */
#define RIG_TEMP_LIMIT_MIN_C 0     /* the range that `temp` accepts */
#define RIG_TEMP_LIMIT_MAX_C 100

/* The lost-step check (spec, "Lost-step detection"). The baseline step
 * (ticket #38) sets the tolerance later. The default is above the
 * backlash (approximately 53 microsteps) and the lag in a ramp: at 64,
 * each reversal stopped with a false loss (bench, 2026-12-08). One
 * motor stall is 32 microsteps, and a real stall is a series of stalls. */
#define RIG_TOL_DEFAULT  128     /* microsteps, about 22 counts */
#define RIG_TOL_MIN      6       /* one count */
#define RIG_TOL_MAX      24000   /* one output revolution */

typedef enum {
    RIG_HOME_NONE,      /* no home step */
    RIG_HOME_LIFT,      /* up, until the switch opens */
    RIG_HOME_BACKOFF,   /* slowly down, until the switch closes: position 0 */
    RIG_HOME_MARGIN,    /* down RIG_HOME_MARGIN_STEPS, clear of the switch */
} rig_home_t;

typedef struct {
    const rig_ports_t *io;
    rig_config_t cfg;
    rig_state_t  state;
    int32_t      pos;          /* the absolute position when idle */
    int32_t      move_from;    /* the current move */
    int32_t      move_target;
    uint32_t     move_interval_us;
    bool         stop_sent;    /* a stop of the current move was requested */
    uint8_t      unit;         /* the installed unit; 0 = not set */
    rig_drv_t    drv;
    bool         enabled;      /* the driver is enabled (a move enabled it) */
    bool         spread;       /* SpreadCycle; false = StealthChop2 */
    bool         home_required;
    uint32_t     drv_status;   /* the last DRV_STATUS that was read */
    uint32_t     sg_result;    /* the last SG_RESULT that was read */
    uint8_t      read_fails;   /* failed driver reads in sequence */
    uint8_t      ol_reads;     /* open-load reads in sequence, in slow motion */
    char         drv_msg[RIG_MSG_LEN];  /* why the driver is down or in fault */
    /* the top limit switch */
    bool         limit_open;   /* the last state from the adapter */
    bool         limit_fault;  /* it opened outside a home step; `continue` clears it */
    /* the home step */
    rig_home_t   home;         /* the phase; RIG_HOME_NONE = no home step */
    bool         home_abort;   /* stop, a fault or the limit ended the home step */
    bool         home_hit;     /* LIFT: the switch opened */
    bool         home_closed;  /* BACKOFF: the switch closed */
    int32_t      home_zero;    /* BACKOFF: the position where the switch closed */
    /* the temperature and otpw pause */
    bool         temp_valid;   /* the last read was valid */
    int16_t      temp_c10;     /* the last valid read, in 0.1 °C */
    uint8_t      temp_age_s;   /* seconds (ticks) since the last valid read */
    int16_t      pause_c10;    /* the limits */
    int16_t      resume_c10;
    bool         hot;          /* at or above pause_c10, until below resume_c10 */
    bool         otpw;         /* the last DRV_STATUS had otpw */
    bool         paused;       /* hot, otpw or no temperature: no new move */
    char         pause_why[RIG_MSG_LEN];
    /* the lost-step check */
    int32_t      tol[2];       /* for each unit, in microsteps */
    bool         loss_seen;    /* the current move had a loss */
    bool         boot_checked; /* the interrupted-run check is done */
    bool         run_valid;    /* from the config, for the boot check */
    rig_run_t    run;
} rig_t;

/* The motor and IRUN of a unit (1-based), or NULL for a unit that is not
 * known. */
typedef struct {
    const char *motor;
    uint8_t     irun;
} rig_unit_t;
const rig_unit_t *rig_unit(uint8_t unit);

void rig_init(rig_t *r, const rig_ports_t *io, const rig_config_t *cfg);
void rig_handle(rig_t *r, const rig_event_t *ev);

#endif /* RIG_CTL_H */
