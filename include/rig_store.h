#ifndef RIG_STORE_H
#define RIG_STORE_H

/* NVS storage of the test rig (adapter, no decisions). Namespace "rig".
 * The blind firmware uses the namespace "blind" in the same partition.
 * The rig does not touch it, so the board can go back to a blind. */

#include <stdint.h>
#include "esp_err.h"

/* Open the NVS partition. It does not erase the partition when it cannot
 * open it: the partition also has the data of the blind firmware. */
esp_err_t rig_store_init(void);

/* The installed unit, or 0 when no unit was set. */
uint8_t rig_store_load_unit(void);

esp_err_t rig_store_save_unit(uint8_t unit);

#endif /* RIG_STORE_H */
