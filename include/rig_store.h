#ifndef RIG_STORE_H
#define RIG_STORE_H

/* NVS storage of the test rig (adapter, no decisions). Namespace "rig":
 * the installed unit and the network settings.
 * The blind firmware uses the namespace "blind" in the same partition.
 * The rig does not touch it, so the board can go back to a blind. */

#include <stdint.h>
#include "esp_err.h"
#include "rig_net_cfg.h"

/* Open the NVS partition. It does not erase the partition when it cannot
 * open it: the partition also has the data of the blind firmware. */
esp_err_t rig_store_init(void);

/* The installed unit, or 0 when no unit was set. */
uint8_t rig_store_load_unit(void);

esp_err_t rig_store_save_unit(uint8_t unit);

/* The network settings. A key that is not in NVS gives "". */
void rig_store_load_net(rig_net_cfg_t *cfg);
esp_err_t rig_store_save_wifi(const char *ssid, const char *pass);
esp_err_t rig_store_save_mqtt(const char *uri, const char *user, const char *pass);

#endif /* RIG_STORE_H */
