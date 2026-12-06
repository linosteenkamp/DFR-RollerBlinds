#ifndef RIG_CONSOLE_H
#define RIG_CONSOLE_H

/* The serial console of the test rig, on the USB-Serial-JTAG port. It is an
 * adapter. It makes no decisions:
 *   - A reader task reads lines, gives them to rig_cmd_parse(), and puts a
 *     RIG_EVT_CMD or RIG_EVT_BAD_CMD item in the dispatcher queue.
 *   - The serial-only network commands (wifi, mqtt, net) do not go to the
 *     queue. The reader task saves the settings or shows the state.
 *   - rig_console_publish() writes "<topic> <json>" lines. rig_main sends
 *     each record to the console and to MQTT. */

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "rig_record.h"

/* Install the USB-Serial-JTAG driver and start the reader and writer
 * tasks. cmd_q has items of sizeof(rig_event_t). */
esp_err_t rig_console_init(QueueHandle_t cmd_q);

/* Parse one command line and put the item in the dispatcher queue. It
 * does not block. The MQTT adapter also uses it for rig/cmd. Returns false
 * when the queue is full. */
bool rig_console_post(const char *line);

/* The publish port. It does not block: it puts the line in the queue of
 * the writer task. When that queue is full, it does not send the line,
 * and it returns false. qos and retain have no effect on the serial console. */
bool rig_console_publish(const rig_record_t *rec, uint8_t qos, bool retain);

#endif /* RIG_CONSOLE_H */
