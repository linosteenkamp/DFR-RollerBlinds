#ifndef RIG_TEMP_H
#define RIG_TEMP_H

/* The DS18B20 on the motor case of the test rig (adapter, no decisions).
 *
 * One sensor on the 1-Wire bus (Skip ROM), with the 4.7 kΩ pull-up on the
 * board. The RMT peripheral makes the bus timing, so the step ISR is never
 * blocked. A task reads the sensor about each 2 s (12 bit, 750 ms
 * conversion) and puts RIG_EVT_TEMP in the dispatcher queue. A failed read
 * (no sensor, CRC error) gives an event with valid = false. When the queue
 * is full, the read is dropped. */

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

esp_err_t rig_temp_init(int gpio, QueueHandle_t q);

#endif /* RIG_TEMP_H */
