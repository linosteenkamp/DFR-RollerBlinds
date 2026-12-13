/**
 * DFR gearbox test rig — wiring. All the decisions are in rig_ctl.c. This
 * file has the GPIO map and the constants, the module init, the ports
 * table that connects rig_ctl to the real modules, and the dispatcher loop
 * that gives rig_ctl one event at a time.
 *
 * The rig firmware has no Zigbee and no keypad. It takes commands from the
 * serial console and from MQTT (rig/cmd), and sends each record to both. Refer to RIG_GUIDE.md and
 * to the spec docs/superpowers/specs/2026-11-21-gearbox-test-rig-design.md.
 */
#include <string.h>
#include <time.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "motion.h"
#include "ramp.h"
#include "rf_switch.h"
#include "rig_console.h"
#include "rig_ctl.h"
#include "rig_enc.h"
#include "rig_event.h"
#include "rig_limit.h"
#include "rig_net.h"
#include "rig_store.h"
#include "rig_temp.h"
#include "tmc_uart.h"

static const char *TAG = "RIG";

/* ---- GPIO map: XIAO ESP32C6, D-number → GPIO (refer to the spec) ----
 * The rig board is the carrier board rev A (bench1). The driver pins are
 * the same as on the blind. D4 and D5 are not used: the keypad filter of
 * the carrier board puts 100 nF on them, which is too slow for I²C. */
#define PIN_STEP     19     /* D8 */
#define PIN_DIR      17     /* D7 */
#define PIN_EN       20     /* D9 */
#define PIN_UART_TX  18     /* D10, through 1 kΩ to PDN_UART */
#define PIN_UART_RX  0      /* D0, J9 pin 3, wired to PDN_UART */
#define PIN_ONEWIRE  1      /* D1, J9 pin 4: DS18B20, 4.7 kΩ pull-up on the board */
#define PIN_SCL      2      /* D2, J8 pin 2 (LED output, 150 Ω): AS5600 SCL */
#define PIN_LIMIT    21     /* D3, J8 pin 3 (FN): KW11-2 to GND */
/* bench1 has the KW11-2 on its NO contact (the owner accepted the risk on
 * 2026-12-06). A broken wire is then NOT found. The spec wiring is NC:
 * set this to false after the wire moves to NC. */
#define LIMIT_NORMALLY_OPEN true
#define PIN_SDA      16     /* D6, J9 pin 5: AS5600 SDA */
/* +1 when the AS5600 angle increases with + steps (up). The bench check
 * in RIG_GUIDE.md finds the sign. */
#define ENC_SIGN     1
#define PIN_RF_SW_EN 3      /* low = switch enabled */
#define PIN_RF_ANT   14     /* low = ceramic, high = U.FL */

/* ---- motion: the same acceleration as the blind (spec, story 40) ---- */
#define START_US     500
#define ACCEL_STEPS  800
/* The travel is about 13.6 output revolutions (326 400 microsteps). The
 * cap is a safety limit for one move, a little more than the full travel. */
#define HARD_CAP     400000

/* The speed sweep needs 40 µs (spec, story 38). The rig env sets the floor
 * with a build flag. This check stops a build that did not get the flag. */
_Static_assert(RAMP_MIN_CRUISE_US == 40u, "the rig env must set RAMP_MIN_CRUISE_US=40u");

#define TMC_BAUD      115200
#define TICK_US       1000000   /* the driver check, each second */

#define CMD_QUEUE_LEN 8

static QueueHandle_t    s_queue;    /* commands */
static QueueHandle_t    s_done_q;   /* motion_done_t only, one slot */
static QueueSetHandle_t s_qset;     /* s_queue + s_done_q */
static rig_t            s_rig;      /* owned by the dispatcher task */

/* The publish port: each record goes to the serial console and to MQTT.
 * The two calls do not block. The result is true when one of them sent it. */
static bool publish_all(const rig_record_t *rec, uint8_t qos, bool retain)
{
    bool con = rig_console_publish(rec, qos, retain);
    bool net = rig_net_publish(rec, qos, retain);
    return con || net;
}

/* The time for the fault log: UTC seconds, or 0 before SNTP set the clock. */
static uint32_t now_s(void)
{
    time_t t = time(NULL);
    return t > 1700000000 ? (uint32_t)t : 0;
}

static const rig_ports_t PORTS = {
    .motion_start = motion_start,
    .motion_stop  = motion_stop,
    .motion_halt  = motion_halt,
    .motion_steps = motion_current_steps,
    .publish      = publish_all,
    .drv_write    = tmc_uart_write,
    .drv_read     = tmc_uart_read,
    .drv_hold     = motion_set_hold_at_idle,
    .save_unit    = rig_store_save_unit,
    .save_tolerance = rig_store_save_tolerance,
    .save_run     = rig_store_save_run,
    .enc_arm      = rig_enc_arm,
    .enc_disarm   = rig_enc_disarm,
    .enc_read     = rig_enc_read,
    .enc_peak     = rig_enc_peak,
    .now_s        = now_s,
    .save_weight  = rig_store_save_weight,
    .save_pad     = rig_store_save_pad,
    .save_unit_data = rig_store_save_unit_data,
};

/* The tick timer posts RIG_EVT_TICK. When the queue is full, the tick is
 * dropped: the next tick comes one second later. */
static void tick_cb(void *arg)
{
    (void)arg;
    rig_event_t ev = { .type = RIG_EVT_TICK };
    (void)xQueueSend(s_queue, &ev, 0);
}

static void dispatcher_task(void *pv)
{
    (void)pv;
    rig_event_t ev;
    uint32_t done_fail_seen = 0;
    for (;;) {
        QueueSetMemberHandle_t q = xQueueSelectFromSet(s_qset, portMAX_DELAY);
        if (q == NULL) continue;
        if (q == s_done_q) {
            /* motion posts its own type; convert it to the rig event. */
            motion_done_t d;
            if (xQueueReceive(s_done_q, &d, 0) != pdTRUE) continue;
            ev = (rig_event_t){ .type = RIG_EVT_MOTION_DONE,
                                .done = { .steps = d.steps, .completed = d.completed } };
        } else if (xQueueReceive(q, &ev, 0) != pdTRUE) {
            continue;
        }
        rig_handle(&s_rig, &ev);
        uint32_t f = motion_done_post_failures();
        if (f != done_fail_seen) {
            done_fail_seen = f;
            ESP_LOGE(TAG, "motion_done post failed (%lu)", (unsigned long)f);
        }
    }
}

void app_main(void)
{
    /* Set the RF switch before Wi-Fi starts. */
    ESP_ERROR_CHECK(rf_switch_init(PIN_RF_SW_EN, PIN_RF_ANT, RF_ANT_UFL));

    s_queue = xQueueCreate(CMD_QUEUE_LEN, sizeof(rig_event_t));
    configASSERT(s_queue);
    s_done_q = xQueueCreate(1, sizeof(motion_done_t));
    configASSERT(s_done_q);
    s_qset = xQueueCreateSet(CMD_QUEUE_LEN + 1);        /* the sum of the member lengths */
    configASSERT(s_qset);
    xQueueAddToSet(s_queue, s_qset);        /* the two are empty here, as required */
    xQueueAddToSet(s_done_q, s_qset);

    /* NVS has the installed unit. If NVS does not open, the rig runs, but
     * it cannot keep the unit. The rig does not erase NVS: the partition
     * also has the data of the blind firmware. */
    uint8_t unit = 0;
    int32_t tol[RIG_UNIT_COUNT] = { 0 };
    rig_run_t run = { 0 };
    bool run_valid = false;
    int32_t weight_g = 0, pad_mm = 0;
    static rig_unit_data_t ud[RIG_UNIT_COUNT];   /* static: about 1 KB, not on the stack */
    static rig_net_cfg_t net;   /* all zero = no network when NVS does not open */
    esp_err_t nerr = rig_store_init();
    if (nerr == ESP_OK) {
        unit = rig_store_load_unit();
        for (int i = 0; i < RIG_UNIT_COUNT; i++) tol[i] = rig_store_load_tolerance((uint8_t)(i + 1));
        run_valid = rig_store_load_run(&run);
        weight_g = rig_store_load_weight();
        pad_mm = rig_store_load_pad();
        for (int i = 0; i < RIG_UNIT_COUNT; i++) rig_store_load_unit_data((uint8_t)(i + 1), &ud[i]);
        rig_store_load_net(&net);
    } else {
        ESP_LOGE(TAG, "NVS init failed (%s)", esp_err_to_name(nerr));
    }

    static rig_config_t cfg;
    cfg = (rig_config_t){
        .start_us        = START_US,
        .accel_steps     = ACCEL_STEPS,
        .min_interval_us = RAMP_MIN_CRUISE_US,   /* the rig env sets 40 µs */
        .max_interval_us = RAMP_MAX_CRUISE_US,
        .hard_cap        = HARD_CAP,
        .unit            = unit,
        .tolerance       = { tol[0], tol[1] },
        .run_valid       = run_valid,
        .run             = run,
        .weight_g        = weight_g,
        .pad_mm          = pad_mm,
    };
    for (int i = 0; i < RIG_UNIT_COUNT; i++) cfg.data[i] = ud[i];
    rig_init(&s_rig, &PORTS, &cfg);
    ESP_ERROR_CHECK(tmc_uart_init(PIN_UART_TX, PIN_UART_RX, TMC_BAUD));

    motion_pins_t pins = { .gpio_step = PIN_STEP, .gpio_dir = PIN_DIR, .gpio_en = PIN_EN };
    ESP_ERROR_CHECK(motion_init(&pins, s_done_q));
    /* The driver stays disabled until the first move. rig_ctl sets hold at
     * idle for each move, and clears it for `release` and a driver fault. */
    motion_set_hold_at_idle(false);

    /* The limit adapter sends the state of the switch now, and each
     * change at the front of the queue. */
    ESP_ERROR_CHECK(rig_limit_init(PIN_LIMIT, LIMIT_NORMALLY_OPEN, s_queue));

    /* A failed init does not stop the rig: the status shows no angle, and
     * the interrupted-run check waits for an angle. */
    esp_err_t eerr = rig_enc_init(PIN_SDA, PIN_SCL, ENC_SIGN, s_queue);
    if (eerr != ESP_OK) ESP_LOGE(TAG, "AS5600 init failed (%s)", esp_err_to_name(eerr));

    /* A failed init does not stop the rig: with no temperature, rig_ctl
     * pauses after 10 s. */
    esp_err_t terr = rig_temp_init(PIN_ONEWIRE, s_queue);
    if (terr != ESP_OK) ESP_LOGE(TAG, "DS18B20 init failed (%s)", esp_err_to_name(terr));

    ESP_ERROR_CHECK(rig_console_init(s_queue));
    /* After the console: MQTT puts its commands in the queue through it.
     * A network fault does not stop the rig: the console still works. */
    esp_err_t werr = rig_net_init(&net);
    if (werr != ESP_OK) ESP_LOGE(TAG, "network init failed (%s)", esp_err_to_name(werr));
    memset(&net, 0, sizeof net);   /* rig_net keeps its own copy */

    xTaskCreate(dispatcher_task, "dispatcher", 8192, NULL, 6, NULL);   /* the JSON of two publish ports */

    const esp_timer_create_args_t targs = { .callback = tick_cb, .name = "rig_tick" };
    esp_timer_handle_t tick;
    ESP_ERROR_CHECK(esp_timer_create(&targs, &tick));
    ESP_ERROR_CHECK(esp_timer_start_periodic(tick, TICK_US));

    ESP_LOGI(TAG, "test rig ready, unit %u. Commands: move <steps> <interval_us>, stop, "
                  "status, unit <1|2>, release, continue, mode <stealth|spread>, home, temp <pause_c> <resume_c>, tolerance <microsteps>, weight <kg>, pad <mm>, baseline, backlash, summary "
                  "(interval_us %u..%u). Serial only: wifi, mqtt, net", (unsigned)unit, (unsigned)RAMP_MIN_CRUISE_US,
             (unsigned)RAMP_MAX_CRUISE_US);
}
