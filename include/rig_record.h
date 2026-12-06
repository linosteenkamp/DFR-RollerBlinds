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
} rig_topic_t;

#define RIG_NAME_LEN 24

typedef struct {
    rig_topic_t topic;
    uint8_t     unit;              /* for the topics of a unit; 0 = no unit */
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
    };
} rig_record_t;

/* Write the topic, for example "rig/1/move" or "rig/status", into buf
 * (NUL-terminated). Returns the length, or -1 when buf is too small. */
int rig_record_topic(const rig_record_t *rec, char *buf, size_t len);

/* The driver state text, for example "ready". */
const char *rig_drv_name(rig_drv_t drv);

/* The magnet text, for example "ok". */
const char *rig_magnet_name(rig_magnet_t m);

/* The state text, for example "idle". */
const char *rig_state_name(rig_state_t state);

/* Write the record as one JSON object into buf (NUL-terminated). Returns
 * the length, or -1 when buf is too small. */
int rig_record_json(const rig_record_t *rec, char *buf, size_t len);

#endif /* RIG_RECORD_H */
