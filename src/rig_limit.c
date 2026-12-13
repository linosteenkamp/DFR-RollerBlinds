/**
 * @file rig_limit.c
 * @brief The top limit switch of the test rig (adapter). Refer to rig_limit.h.
 */
#include "rig_limit.h"

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_timer.h"

#include "key_filter.h"
#include "rig_event.h"

#define SAMPLE_US      1000   /* one read each 1 ms */
#define FILTER_SAMPLES 10     /* 10 ms from one rail to the other: contact bounce */

static int           s_gpio;
static QueueHandle_t s_queue;
static key_filter_t  s_filter;   /* only the timer callback uses it after init */
static bool          s_pending;  /* the last change is not in the queue yet */
static int           s_open_level;   /* the debounced level for "open" */

static void post(void)
{
    rig_event_t ev = { .type = RIG_EVT_LIMIT,
                       .limit = { .open = key_filter_level(&s_filter) == s_open_level } };
    s_pending = xQueueSendToFront(s_queue, &ev, 0) != pdTRUE;
}

static void sample_cb(void *arg)
{
    (void)arg;
    if (key_filter_sample(&s_filter, gpio_get_level(s_gpio)) || s_pending) post();
}

esp_err_t rig_limit_init(int gpio, bool normally_open, QueueHandle_t q)
{
    s_open_level = normally_open ? 0 : 1;
    s_gpio  = gpio;
    s_queue = q;
    /* The carrier board also has a 4.7 kΩ pull-up and an RC filter on D3. */
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << gpio,
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
    };
    esp_err_t err = gpio_config(&io);
    if (err != ESP_OK) return err;

    key_filter_init(&s_filter, FILTER_SAMPLES, gpio_get_level(gpio));
    post();   /* the state at the start */

    const esp_timer_create_args_t targs = { .callback = sample_cb, .name = "rig_limit" };
    esp_timer_handle_t t;
    err = esp_timer_create(&targs, &t);
    if (err != ESP_OK) return err;
    return esp_timer_start_periodic(t, SAMPLE_US);
}
