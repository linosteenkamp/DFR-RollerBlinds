#ifndef RIG_STORE_H
#define RIG_STORE_H

/* NVS storage of the test rig (adapter, no decisions). Namespace "rig":
 * the installed unit, the network settings, the tolerance of each unit
 * and the run state of the last move.
 * The blind firmware uses the namespace "blind" in the same partition.
 * The rig does not touch it, so the board can go back to a blind. */

#include <stdint.h>
#include "esp_err.h"
#include "rig_ctl.h"
#include "rig_net_cfg.h"

/* Open the NVS partition. It does not erase the partition when it cannot
 * open it: the partition also has the data of the blind firmware. */
esp_err_t rig_store_init(void);

/* The installed unit, or 0 when no unit was set. */
uint8_t rig_store_load_unit(void);

esp_err_t rig_store_save_unit(uint8_t unit);

/* The tolerance of a unit in microsteps, or 0 when none was set. */
int32_t rig_store_load_tolerance(uint8_t unit);
esp_err_t rig_store_save_tolerance(uint8_t unit, int32_t tolerance);

/* The run state. load returns false when NVS has none. NVS does not
 * write a value that did not change. */
bool rig_store_load_run(rig_run_t *run);
esp_err_t rig_store_save_run(const rig_run_t *run);

/* The weight in grams and the pad depth in mm; 0 when none was set. */
int32_t rig_store_load_weight(void);
esp_err_t rig_store_save_weight(int32_t grams);
int32_t rig_store_load_pad(void);
esp_err_t rig_store_save_pad(int32_t mm);

/* The data of a unit (baselines and summary), one blob. A blob of
 * another size or version loads as all zero. */
void rig_store_load_unit_data(uint8_t unit, rig_unit_data_t *data);
esp_err_t rig_store_save_unit_data(uint8_t unit, const rig_unit_data_t *data);

/* The network settings. A key that is not in NVS gives "". */
void rig_store_load_net(rig_net_cfg_t *cfg);
esp_err_t rig_store_save_wifi(const char *ssid, const char *pass);
esp_err_t rig_store_save_mqtt(const char *uri, const char *user, const char *pass);

#endif /* RIG_STORE_H */
