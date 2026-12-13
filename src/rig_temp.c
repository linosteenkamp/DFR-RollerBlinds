/**
 * @file rig_temp.c
 * @brief The DS18B20 on the motor case of the test rig (adapter). Refer to
 *        rig_temp.h.
 */
#include "rig_temp.h"

#include <math.h>
#include <stdbool.h>

#include "ds18b20.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "onewire_bus.h"

#include "rig_event.h"

static const char *TAG = "RIG_TEMP";

#define PERIOD_MS 2000   /* one read each 2 s, with the conversion */

static QueueHandle_t           s_queue;
static onewire_bus_handle_t    s_bus;
static ds18b20_device_handle_t s_dev;

static void post(bool valid, float c)
{
    rig_event_t ev = { .type = RIG_EVT_TEMP,
                       .temp = { .valid = valid,
                                 .c10 = valid ? (int16_t)lroundf(c * 10.0f) : 0 } };
    (void)xQueueSend(s_queue, &ev, 0);
}

static void temp_task(void *pv)
{
    (void)pv;
    bool was_ok = true;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        float c = 0;
        /* The conversion call waits 800 ms (vTaskDelay) in the component. */
        esp_err_t err = ds18b20_trigger_temperature_conversion(s_dev);
        if (err == ESP_OK) err = ds18b20_get_temperature(s_dev, &c);
        bool ok = err == ESP_OK && c > -55.0f && c < 125.0f;
        if (ok != was_ok) {
            if (ok) ESP_LOGI(TAG, "DS18B20 reads again");
            else    ESP_LOGW(TAG, "DS18B20 read failed (%s)", esp_err_to_name(err));
            was_ok = ok;
        }
        post(ok, c);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(PERIOD_MS));
    }
}

esp_err_t rig_temp_init(int gpio, QueueHandle_t q)
{
    s_queue = q;
    /* The components log each failed read. The task logs only a change. */
    esp_log_level_set("ds18b20", ESP_LOG_NONE);
    esp_log_level_set("1-wire.rmt", ESP_LOG_NONE);
    const onewire_bus_config_t bcfg = { .bus_gpio_num = gpio };   /* pull-up on the board */
    const onewire_bus_rmt_config_t rcfg = { .max_rx_bytes = 10 };  /* 9-byte scratchpad */
    esp_err_t err = onewire_new_bus_rmt(&bcfg, &rcfg, &s_bus);
    if (err != ESP_OK) return err;
    const ds18b20_config_t dcfg = {};
    err = ds18b20_new_single_device(s_bus, &dcfg, &s_dev);
    if (err != ESP_OK) return err;
    /* No sensor gives an error here. The task still runs and sends
     * valid = false, so that rig_ctl pauses. */
    err = ds18b20_set_resolution(s_dev, DS18B20_RESOLUTION_12B);
    if (err != ESP_OK) ESP_LOGW(TAG, "set resolution failed (%s)", esp_err_to_name(err));
    if (xTaskCreate(temp_task, "rig_temp", 3072, NULL, 2, NULL) != pdPASS) return ESP_ERR_NO_MEM;
    return ESP_OK;
}
