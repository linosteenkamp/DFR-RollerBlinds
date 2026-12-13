#ifndef RIG_ENC_H
#define RIG_ENC_H

/* The AS5600 on the output of the test rig, and the lost-step sampler
 * (adapter, no decisions).
 *
 * I²C at 400 kHz. The adapter sets the fast filter in CONF (RAM only, not
 * burned), so that the angle lags less than 0.3 ms. A task reads the angle
 * and the step count together: each 1 ms while armed, and each 100 ms at
 * idle (for status). While armed, it gives each sample to skip_check. At
 * the first loss of the move, it puts RIG_EVT_LOSS at the FRONT of the
 * dispatcher queue. The task has a higher priority than the dispatcher
 * and the network, so that a serial or network write never delays it. */

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "rig_record.h"

/* sign: +1 when the angle increases with + steps (up), -1 when it decreases. */
esp_err_t rig_enc_init(int gpio_sda, int gpio_scl, int8_t sign, QueueHandle_t q);

/* The ports of rig_ctl. They do not block. */
void rig_enc_arm(int32_t tolerance);
void rig_enc_disarm(void);
bool rig_enc_read(uint16_t *raw, rig_magnet_t *magnet);
/* The largest |difference| of the last armed move, in microsteps; -1 =
 * the move had no good sample. */
int32_t rig_enc_peak(void);

#endif /* RIG_ENC_H */
