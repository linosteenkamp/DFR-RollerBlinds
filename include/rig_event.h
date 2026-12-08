#ifndef RIG_EVENT_H
#define RIG_EVENT_H

/* The queue item of the test rig firmware. The serial console, MQTT and
 * the dispatcher share it. Only the dispatcher task gives it to
 * rig_handle(). Pure C, with no ESP-IDF headers, for the host tests. */

#include <stdbool.h>
#include <stdint.h>

/* The length of a message text, with the NUL at the end. */
#define RIG_MSG_LEN 96

typedef enum {
    RIG_CMD_MOVE,     /* move <steps> <interval_us> */
    RIG_CMD_STOP,     /* stop */
    RIG_CMD_STATUS,   /* status */
    RIG_CMD_UNIT,     /* unit <1|2> */
    RIG_CMD_RELEASE,  /* release: disable the driver */
    RIG_CMD_CONTINUE, /* continue: clear a driver fault */
    RIG_CMD_MODE,     /* mode <stealth|spread> */
    RIG_CMD_HOME,     /* home: find the top limit switch, and set position 0 */
    RIG_CMD_TEMP,     /* temp <pause_c> <resume_c>: the limits until the next reset */
    RIG_CMD_TOLERANCE,/* tolerance <microsteps>: the loss limit of the unit (NVS) */
    RIG_CMD_WEIGHT,   /* weight <kg>: the load on the cord (NVS) */
    RIG_CMD_PAD,      /* pad <mm>: the depth of the floor pad below position 0 (NVS) */
    RIG_CMD_BASELINE, /* baseline: measure the normal difference, set the tolerance */
    RIG_CMD_BACKLASH, /* backlash: measure the backlash with the load on the pad */
    RIG_CMD_SUMMARY,  /* summary: publish the totals and the fault log of the unit */
} rig_cmd_type_t;

/* A command that the parser accepted. The parser checks only the syntax.
 * rig_ctl checks the ranges. */
typedef struct {
    rig_cmd_type_t type;
    int32_t  steps;        /* MOVE: signed relative distance in microsteps;
                              TOLERANCE: the tolerance in microsteps;
                              WEIGHT: grams; PAD: mm */
    uint32_t interval_us;  /* MOVE: the step interval at cruise */
    uint8_t  unit;         /* UNIT: the number that the operator typed (1..9) */
    bool     spread;       /* MODE: true = SpreadCycle, false = StealthChop2 */
    int32_t  pause_c;      /* TEMP: pause at or above this, in °C */
    int32_t  resume_c;     /* TEMP: continue below this, in °C */
} rig_cmd_t;

typedef enum {
    RIG_EVT_CMD,          /* .cmd: a command that the parser accepted */
    RIG_EVT_BAD_CMD,      /* .error: the parser rejected a command */
    RIG_EVT_MOTION_DONE,  /* .done: motion stopped */
    RIG_EVT_TICK,         /* each second: examine the driver */
    RIG_EVT_LIMIT,        /* .limit: the top limit switch changed (and once at boot) */
    RIG_EVT_TEMP,         /* .temp: a DS18B20 read, about each 2 s */
    RIG_EVT_LOSS,         /* .loss: the sampler found a lost step (once for each move) */
} rig_event_type_t;

typedef struct {
    rig_event_type_t type;
    union {
        rig_cmd_t cmd;
        char      error[RIG_MSG_LEN];
        struct {
            int32_t steps;      /* the final absolute position */
            bool    completed;  /* false = stopped before the target */
        } done;
        struct {
            bool open;          /* true = open: at the top, or a broken wire */
        } limit;
        struct {
            bool    valid;      /* false = the read failed */
            int16_t c10;        /* the motor case temperature, in 0.1 °C */
        } temp;
        struct {
            int32_t  diff;      /* microsteps: + = the output is ahead, - = behind */
            int32_t  steps;     /* the step count at the sample */
            uint16_t raw;       /* the AS5600 angle at the sample, 0..4095 */
        } loss;
    };
} rig_event_t;

#endif /* RIG_EVENT_H */
