/**
 * @file rig_store.c
 * @brief NVS storage of the test rig (adapter). Refer to rig_store.h.
 */
#include "rig_store.h"

#include "nvs.h"
#include "nvs_flash.h"

#define NS       "rig"
#define KEY_UNIT "unit"

esp_err_t rig_store_init(void)
{
    return nvs_flash_init();
}

uint8_t rig_store_load_unit(void)
{
    nvs_handle_t h;
    uint8_t unit = 0;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return 0;
    if (nvs_get_u8(h, KEY_UNIT, &unit) != ESP_OK) unit = 0;
    nvs_close(h);
    return unit;
}

esp_err_t rig_store_save_unit(uint8_t unit)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    err = nvs_set_u8(h, KEY_UNIT, unit);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}
