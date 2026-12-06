#ifndef RIG_LIMIT_H
#define RIG_LIMIT_H

/* The top limit switch of the test rig (adapter, no decisions).
 *
 * The spec wiring: the KW11-2 NC contact connects the input to GND.
 * Closed = low = normal. Open = high: the hook is at the top, or the wire
 * is broken. With normally_open = true, the NO contact is used: low =
 * at the top. Then a broken wire is NOT found (it reads as "not at the
 * top"). The event always says open = "at the top or fault". A timer
 * reads the input each 1 ms through key_filter. At each change, and once
 * at the start, the adapter puts RIG_EVT_LIMIT at the FRONT of the
 * dispatcher queue, so that rig_ctl can stop the motor at once. When the
 * queue is full, it tries again at the next read. */

#include <stdbool.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

esp_err_t rig_limit_init(int gpio, bool normally_open, QueueHandle_t q);

#endif /* RIG_LIMIT_H */
