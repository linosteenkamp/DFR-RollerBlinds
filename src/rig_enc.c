/**
 * @file rig_enc.c
 * @brief The AS5600 and the lost-step sampler of the test rig (adapter).
 *        Refer to rig_enc.h.
 */
#include "rig_enc.h"

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"

#include "motion.h"
#include "rig_event.h"
#include "skip_check.h"

static const char *TAG = "RIG_ENC";

#define AS5600_ADDR     0x36
#define REG_CONF_H      0x07   /* CONF high byte, then the low byte */
#define REG_STATUS      0x0B   /* STATUS, then RAW ANGLE high (0x0C) and low (0x0D) */
#define STATUS_MH       (1u << 3)
#define STATUS_ML       (1u << 4)
#define STATUS_MD       (1u << 5)
/* CONF: SF = 11 (the fastest filter, 0.286 ms), FTH = 0, WD = 0;
 * PM = NOM, HYST = off, OUTS and PWMF not used. */
#define CONF_H          0x03
#define CONF_L          0x00
#define I2C_HZ          400000
/* At least 2 ticks: at 100 Hz, a timeout under 10 ms rounds down to 0
 * ticks, and each transaction fails at once. */
#define I2C_TIMEOUT_MS  20
#define SAMPLE_US       1000   /* armed: 1 kHz */
#define IDLE_DIV        100    /* idle: one read each 100 samples (10 Hz) */
#define TASK_PRIO       7      /* above the dispatcher (6) and the network */

static i2c_master_dev_handle_t s_dev;
static QueueHandle_t           s_queue;
static TaskHandle_t            s_task;
static int8_t                  s_sign;

/* Shared with the dispatcher (the ports). Short critical sections only. */
static portMUX_TYPE   s_mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t       s_arm_seq;      /* + 1 at each arm */
static bool           s_armed;
static int32_t        s_tol;
static bool           s_have;         /* the last read was good */
static uint16_t       s_raw;
static rig_magnet_t   s_mag = RIG_MAG_NO_REPLY;
static int32_t        s_peak = -1;    /* the peak of the current or last armed move */

static void timer_cb(void *arg)
{
    (void)arg;
    xTaskNotifyGive(s_task);
}

/* One read: STATUS and RAW ANGLE in one transaction. */
static bool read_angle(uint16_t *raw, rig_magnet_t *mag)
{
    uint8_t reg = REG_STATUS, b[3];
    if (i2c_master_transmit_receive(s_dev, &reg, 1, b, sizeof b, I2C_TIMEOUT_MS) != ESP_OK)
        return false;
    *raw = (uint16_t)(((b[1] & 0x0F) << 8) | b[2]);
    if (!(b[0] & STATUS_MD))     *mag = RIG_MAG_NONE;
    else if (b[0] & STATUS_ML)   *mag = RIG_MAG_WEAK;
    else if (b[0] & STATUS_MH)   *mag = RIG_MAG_STRONG;
    else                         *mag = RIG_MAG_OK;
    return true;
}

static void sampler_task(void *pv)
{
    (void)pv;
    skip_check_t sc;
    uint32_t seen_seq = 0, n = 0;
    bool active = false, reported = false;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        portENTER_CRITICAL(&s_mux);
        bool armed = s_armed;
        uint32_t seq = s_arm_seq;
        int32_t tol = s_tol;
        portEXIT_CRITICAL(&s_mux);

        if (!armed) active = false;
        if (!armed && (++n % IDLE_DIV) != 0) continue;

        uint16_t raw;
        rig_magnet_t mag;
        bool ok = read_angle(&raw, &mag);
        int32_t steps = motion_current_steps();   /* directly after the angle */
        portENTER_CRITICAL(&s_mux);
        s_have = ok;
        if (ok) { s_raw = raw; s_mag = mag; } else { s_mag = RIG_MAG_NO_REPLY; }
        portEXIT_CRITICAL(&s_mux);
        if (!armed || !ok) continue;

        if (seq != seen_seq) {          /* a new move: this sample sets the offset */
            seen_seq = seq;
            skip_check_start(&sc, raw, steps, tol, s_sign);
            portENTER_CRITICAL(&s_mux);
            s_peak = 0;
            portEXIT_CRITICAL(&s_mux);
            active = true;
            reported = false;
            continue;
        }
        if (!active || reported) continue;
        int32_t diff;
        bool lost = skip_check_sample(&sc, raw, steps, &diff);
        portENTER_CRITICAL(&s_mux);
        s_peak = sc.peak;
        portEXIT_CRITICAL(&s_mux);
        if (lost) {
            rig_event_t ev = { .type = RIG_EVT_LOSS,
                               .loss = { .diff = diff, .steps = steps, .raw = raw } };
            /* At the front: the dispatcher stops the motor at once. */
            reported = xQueueSendToFront(s_queue, &ev, 0) == pdTRUE;
        }
    }
}

void rig_enc_arm(int32_t tolerance)
{
    portENTER_CRITICAL(&s_mux);
    s_tol = tolerance;
    s_arm_seq++;
    s_armed = true;
    s_peak = -1;          /* no sample of this move yet */
    portEXIT_CRITICAL(&s_mux);
}

void rig_enc_disarm(void)
{
    portENTER_CRITICAL(&s_mux);
    s_armed = false;
    portEXIT_CRITICAL(&s_mux);
}

int32_t rig_enc_peak(void)
{
    portENTER_CRITICAL(&s_mux);
    int32_t p = s_peak;
    portEXIT_CRITICAL(&s_mux);
    return p;
}

bool rig_enc_read(uint16_t *raw, rig_magnet_t *magnet)
{
    portENTER_CRITICAL(&s_mux);
    bool have = s_have;
    *raw = s_raw;
    *magnet = s_mag;
    portEXIT_CRITICAL(&s_mux);
    return have;
}

esp_err_t rig_enc_init(int gpio_sda, int gpio_scl, int8_t sign, QueueHandle_t q)
{
    s_queue = q;
    s_sign  = sign;
    /* The i2c driver logs each failed transaction. The status shows it. */
    esp_log_level_set("i2c.master", ESP_LOG_NONE);
    const i2c_master_bus_config_t bcfg = {
        .i2c_port = -1,
        .sda_io_num = gpio_sda,
        .scl_io_num = gpio_scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,   /* the module has its own pull-ups too */
    };
    i2c_master_bus_handle_t bus;
    esp_err_t err = i2c_new_master_bus(&bcfg, &bus);
    if (err != ESP_OK) return err;
    const i2c_device_config_t dcfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = AS5600_ADDR,
        .scl_speed_hz = I2C_HZ,
    };
    err = i2c_master_bus_add_device(bus, &dcfg, &s_dev);
    if (err != ESP_OK) return err;

    /* The fast filter. A failure here is not fatal: the status shows
     * no_reply until the AS5600 answers, but the lag is larger. */
    const uint8_t conf[3] = { REG_CONF_H, CONF_H, CONF_L };
    err = i2c_master_transmit(s_dev, conf, sizeof conf, I2C_TIMEOUT_MS);
    if (err != ESP_OK) ESP_LOGW(TAG, "AS5600 CONF write failed (%s)", esp_err_to_name(err));

    if (xTaskCreate(sampler_task, "rig_enc", 3072, NULL, TASK_PRIO, &s_task) != pdPASS)
        return ESP_ERR_NO_MEM;
    const esp_timer_create_args_t targs = { .callback = timer_cb, .name = "rig_enc" };
    esp_timer_handle_t t;
    err = esp_timer_create(&targs, &t);
    if (err != ESP_OK) return err;
    return esp_timer_start_periodic(t, SAMPLE_US);
}
