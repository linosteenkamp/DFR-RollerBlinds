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

/* The fault log of a unit: a ring of the last entries. */
#define RIG_FAULT_LOG 32

/* The data of one unit in NVS (one blob): the baselines and the summary.
 * The adapter stores it with a version. A blob of another version or size
 * loads as all zero. */
#define RIG_UNIT_DATA_VERSION 1
typedef struct {
    uint32_t     version;
    bool         has_baseline;   /* the baseline step was done */
    int32_t      baseline_peak;  /* its largest normal difference, microsteps */
    bool         has_backlash;   /* a backlash measurement was done */
    int32_t      backlash_base;  /* the first backlash measurement, microsteps */
    rig_totals_t totals;
    int8_t       last_dir;       /* the direction of the last move: +1, -1, 0 = none */
    uint8_t      log_next;       /* the next entry to write */
    uint8_t      log_count;      /* the entries in the log, up to RIG_FAULT_LOG */
    rig_fault_t  log[RIG_FAULT_LOG];
} rig_unit_data_t;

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
    /* The largest |difference| of the last armed move, in microsteps;
     * -1 = the move had no good sample. */
    int32_t (*enc_peak)(void);
    /* The time in UTC seconds; 0 = SNTP did not set the clock. */
    uint32_t (*now_s)(void);
    /* more storage */
    rig_err_t (*save_weight)(int32_t grams);
    rig_err_t (*save_pad)(int32_t mm);
    rig_err_t (*save_unit_data)(uint8_t unit, const rig_unit_data_t *data);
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
    int32_t  weight_g;         /* from NVS; 0 = not set */
    int32_t  pad_mm;           /* from NVS; 0 = RIG_PAD_DEFAULT_MM */
    rig_unit_data_t data[2];   /* from NVS, for each unit; all zero = none */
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
#define RIG_STALL_STEPS  32      /* one motor stall: 4 full steps at 1/8 microstep */

/* The weight and the pad (spec, "Units and weights", "Procedures"). */
#define RIG_WEIGHT_MAX_G   20000   /* `weight` accepts 0 to 20 kg */
#define RIG_PAD_DEFAULT_MM 1600    /* the floor pad, 1.6 m below position 0 */
#define RIG_PAD_MIN_MM     100
#define RIG_PAD_MAX_MM     1750    /* the move to the pad must be less than the hard cap */
#define RIG_PAD_EXTRA_MM   10      /* lower this much more, so that the cord is slack */
/* The cord length for each output revolution: the tube is 32 mm and the
 * cord is 2 mm, so the centre of the cord is on a 34 mm diameter. */
#define RIG_CORD_UM_PER_REV 106814

/* The procedures. Their transfer moves use RIG_PROC_TOL: it is more than
 * the backlash and the lag in a ramp, but it finds a tooth jump (133 or
 * 400 microsteps) and a series of stalls. */
#define RIG_PROC_TOL       256
#define RIG_PROC_US        300     /* the transfer moves */
#define RIG_BASE_CYCLES    3       /* baseline: cycles of 2 revolutions down and up */
#define RIG_BASE_SWING     48000
#define RIG_BL_REPEATS     3       /* backlash: repeats; each is a move up and a move down */
#define RIG_BL_SWING       1200    /* the measurement move, about 5 mm of cord */
#define RIG_BL_US          1000    /* slow, so that the lag is not in the value */
#define RIG_SUM_SAVE_S     600     /* save the summary after this much motor time */

typedef enum {
    RIG_PROC_NONE,
    RIG_PROC_BASELINE,
    RIG_PROC_BACKLASH,
} rig_proc_t;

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
    int32_t      move_tol;     /* the loss tolerance of the current move */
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
    /* the weight, the pad and the data of each unit */
    int32_t      weight_g;
    int32_t      pad_mm;
    rig_unit_data_t ud[2];
    uint32_t     ud_saved_run_s[2];   /* run_s at the last save */
    /* a procedure (baseline or backlash) */
    rig_proc_t   proc;
    uint8_t      proc_step;    /* the number of moves that ended */
    bool         proc_abort;   /* stop, a fault, a loss or the limit ended it */
    int32_t      proc_start;   /* the position at the start */
    int32_t      proc_peak[2 * RIG_BL_REPEATS];
    int32_t      proc_max;     /* baseline: the largest peak */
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
