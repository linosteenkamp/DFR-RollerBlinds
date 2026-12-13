#ifndef RIG_NET_H
#define RIG_NET_H

/* Wi-Fi, SNTP and MQTT of the test rig (adapter, no decisions).
 *
 *   - Wi-Fi in station mode, with a new connection attempt 5 s after each
 *     disconnection. The rig_main sets the RF switch before this starts.
 *   - SNTP (pool.ntp.org) sets the clock. The time is UTC.
 *   - MQTT to the broker of the settings. The rig subscribes to rig/cmd:
 *     each message is one command line, the same as on the serial console.
 *     The will message sets rig/online to "false" (retained). At each
 *     connection the rig sets rig/online to "true" and sends a `status`
 *     command to the dispatcher, so that rig/status (retained) is current.
 *
 * rig_net_publish() never blocks. It puts the record in the queue of the
 * publish task, which can wait for the network. While MQTT is not
 * connected, the records stay in the queue, and the publish task sends
 * them when the connection comes up. When the queue is full, the new
 * record is dropped: the oldest records (for example the boot events)
 * stay. */

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "rig_net_cfg.h"
#include "rig_record.h"

/* Start the parts that the settings permit: no ssid = no Wi-Fi, no uri =
 * no MQTT. The rig uses changed settings only at the next boot. */
esp_err_t rig_net_init(const rig_net_cfg_t *cfg);

/* The publish port for MQTT. Returns false when it did not queue the record. */
bool rig_net_publish(const rig_record_t *rec, uint8_t qos, bool retain);

/* Write one line about the network state to stdout, for the `net`
 * command. The line contains no password. */
void rig_net_print_state(void);

#endif /* RIG_NET_H */
