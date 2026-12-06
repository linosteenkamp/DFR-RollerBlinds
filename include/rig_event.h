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
} rig_cmd_type_t;

/* A command that the parser accepted. The parser checks only the syntax.
 * rig_ctl checks the ranges. */
typedef struct {
    rig_cmd_type_t type;
    int32_t  steps;        /* MOVE: signed relative distance in microsteps */
    uint32_t interval_us;  /* MOVE: the step interval at cruise */
    uint8_t  unit;         /* UNIT: the number that the operator typed (1..9) */
    bool     spread;       /* MODE: true = SpreadCycle, false = StealthChop2 */
} rig_cmd_t;

typedef enum {
    RIG_EVT_CMD,          /* .cmd: a command that the parser accepted */
    RIG_EVT_BAD_CMD,      /* .error: the parser rejected a command */
    RIG_EVT_MOTION_DONE,  /* .done: motion stopped */
    RIG_EVT_TICK,         /* each second: examine the driver */
    RIG_EVT_LIMIT,        /* .limit: the top limit switch changed (and once at boot) */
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
    };
} rig_event_t;

#endif /* RIG_EVENT_H */
