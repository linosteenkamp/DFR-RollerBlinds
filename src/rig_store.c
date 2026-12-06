/**
 * @file rig_store.c
 * @brief NVS storage of the test rig (adapter). Refer to rig_store.h.
 */
#include "rig_store.h"

#include "nvs.h"
#include <stdio.h>

#include "nvs_flash.h"

#define NS       "rig"
#define KEY_UNIT "unit"
#define KEY_SSID "wifi_ssid"
#define KEY_WPASS "wifi_pass"
#define KEY_URI  "mqtt_uri"
#define KEY_USER "mqtt_user"
#define KEY_MPASS "mqtt_pass"
#define KEY_RUN_MV  "run_mv"
#define KEY_RUN_HM  "run_hm"
#define KEY_RUN_POS "run_pos"
#define KEY_RUN_RAW "run_raw"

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

static void get_str(nvs_handle_t h, const char *key, char *buf, size_t len)
{
    size_t n = len;
    if (nvs_get_str(h, key, buf, &n) != ESP_OK) buf[0] = '\0';
}

void rig_store_load_net(rig_net_cfg_t *cfg)
{
    *cfg = (rig_net_cfg_t){ 0 };
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return;
    get_str(h, KEY_SSID,  cfg->ssid,      sizeof cfg->ssid);
    get_str(h, KEY_WPASS, cfg->wifi_pass, sizeof cfg->wifi_pass);
    get_str(h, KEY_URI,   cfg->uri,       sizeof cfg->uri);
    get_str(h, KEY_USER,  cfg->user,      sizeof cfg->user);
    get_str(h, KEY_MPASS, cfg->mqtt_pass, sizeof cfg->mqtt_pass);
    nvs_close(h);
}

/* Write two or three strings, then one commit. */
static esp_err_t save_strs(const char *k1, const char *v1, const char *k2, const char *v2,
                           const char *k3, const char *v3)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    err = nvs_set_str(h, k1, v1);
    if (err == ESP_OK) err = nvs_set_str(h, k2, v2);
    if (err == ESP_OK && k3 != NULL) err = nvs_set_str(h, k3, v3);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}

esp_err_t rig_store_save_wifi(const char *ssid, const char *pass)
{
    return save_strs(KEY_SSID, ssid, KEY_WPASS, pass, NULL, NULL);
}

esp_err_t rig_store_save_mqtt(const char *uri, const char *user, const char *pass)
{
    return save_strs(KEY_URI, uri, KEY_USER, user, KEY_MPASS, pass);
}

/* "tol1", "tol2" */
static void tol_key(uint8_t unit, char key[8])
{
    snprintf(key, 8, "tol%u", (unsigned)unit);
}

int32_t rig_store_load_tolerance(uint8_t unit)
{
    nvs_handle_t h;
    char key[8];
    int32_t tol = 0;
    tol_key(unit, key);
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return 0;
    if (nvs_get_i32(h, key, &tol) != ESP_OK) tol = 0;
    nvs_close(h);
    return tol;
}

esp_err_t rig_store_save_tolerance(uint8_t unit, int32_t tolerance)
{
    nvs_handle_t h;
    char key[8];
    tol_key(unit, key);
    esp_err_t err = nvs_open(NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    err = nvs_set_i32(h, key, tolerance);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}

bool rig_store_load_run(rig_run_t *run)
{
    nvs_handle_t h;
    uint8_t mv = 1, hm = 0;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return false;
    bool ok = nvs_get_i32(h, KEY_RUN_POS, &run->pos) == ESP_OK &&
              nvs_get_u16(h, KEY_RUN_RAW, &run->raw) == ESP_OK &&
              nvs_get_u8(h, KEY_RUN_MV, &mv) == ESP_OK &&
              nvs_get_u8(h, KEY_RUN_HM, &hm) == ESP_OK;
    nvs_close(h);
    run->moving = mv != 0;
    run->homed  = hm != 0;
    return ok;
}

esp_err_t rig_store_save_run(const rig_run_t *run)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    /* A move start writes moving = 1 first. A move end writes moving = 0
     * last. Thus a power loss between two writes always leaves moving = 1. */
    if (run->moving) err = nvs_set_u8(h, KEY_RUN_MV, 1);
    if (err == ESP_OK) err = nvs_set_u8(h, KEY_RUN_HM, run->homed ? 1 : 0);
    if (err == ESP_OK) err = nvs_set_i32(h, KEY_RUN_POS, run->pos);
    if (err == ESP_OK) err = nvs_set_u16(h, KEY_RUN_RAW, run->raw);
    if (err == ESP_OK && !run->moving) err = nvs_set_u8(h, KEY_RUN_MV, 0);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}
