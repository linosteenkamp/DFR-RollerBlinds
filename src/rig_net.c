/**
 * @file rig_net.c
 * @brief Wi-Fi, SNTP and MQTT of the test rig (adapter). Refer to rig_net.h.
 *        It makes no decisions. It never writes a password to the log.
 */
#include "rig_net.h"

#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mqtt_client.h"

#include "rig_cmd.h"
#include "rig_console.h"
#include "rig_store.h"

static const char *TAG = "RIG_NET";

#define TOPIC_CMD     "rig/cmd"
#define TOPIC_ONLINE  "rig/online"
#define CLIENT_ID     "dfr-rig"
#define RECONNECT_US  5000000   /* Wi-Fi: wait 5 s before the next attempt */
#define PUB_DEPTH     16      /* the records of approximately 1 min with no network */
#define PUB_WAIT_MS   100     /* the publish task: the interval of the connection check */
#define PUB_TOPIC_LEN 32
#define PUB_JSON_LEN  800       /* the status with the totals; a reply text can become 6 times longer in JSON */
#define TIME_VALID    1700000000   /* before this, SNTP did not set the clock */

typedef struct {
    char    topic[PUB_TOPIC_LEN];
    uint8_t qos;
    bool    retain;
    char    json[PUB_JSON_LEN];
} pub_msg_t;

static rig_net_cfg_t            s_cfg;     /* the settings at boot; the client keeps pointers */
static esp_netif_t             *s_netif;
static esp_timer_handle_t       s_reconnect;
static esp_mqtt_client_handle_t s_client;
static QueueHandle_t            s_pub_q;
static volatile bool            s_wifi_up;
static volatile bool            s_mqtt_up;

/* ------------------------------------------------------------------ Wi-Fi */

static void reconnect_cb(void *arg)
{
    (void)arg;
    esp_wifi_connect();
}

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        /* Log each new reason once, not at each attempt. Refer to
         * wifi_err_reason_t, for example 201 = the network was not found. */
        static int last_reason = -1;
        const wifi_event_sta_disconnected_t *d = data;
        if (s_wifi_up || d->reason != last_reason)
            ESP_LOGW(TAG, "wifi down (reason %d, rssi %d)", d->reason, d->rssi);
        last_reason = d->reason;
        s_wifi_up = false;
        esp_timer_stop(s_reconnect);   /* ESP_ERR_INVALID_STATE when it is not running */
        esp_timer_start_once(s_reconnect, RECONNECT_US);
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *e = data;
        ESP_LOGI(TAG, "wifi up, ip " IPSTR, IP2STR(&e->ip_info.ip));
        s_wifi_up = true;
    }
}

static esp_err_t wifi_start(void)
{
    esp_err_t err = esp_netif_init();
    if (err != ESP_OK) return err;
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return err;
    s_netif = esp_netif_create_default_wifi_sta();
    if (s_netif == NULL) return ESP_FAIL;

    wifi_init_config_t icfg = WIFI_INIT_CONFIG_DEFAULT();
    err = esp_wifi_init(&icfg);
    if (err != ESP_OK) return err;
    /* The rig keeps the settings in its own NVS namespace only. */
    esp_wifi_set_storage(WIFI_STORAGE_RAM);

    const esp_timer_create_args_t targs = { .callback = reconnect_cb, .name = "wifi_retry" };
    err = esp_timer_create(&targs, &s_reconnect);
    if (err != ESP_OK) return err;
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event, NULL);

    wifi_config_t wc = { 0 };
    memcpy(wc.sta.ssid, s_cfg.ssid, strlen(s_cfg.ssid));
    memcpy(wc.sta.password, s_cfg.wifi_pass, strlen(s_cfg.wifi_pass));
    wc.sta.threshold.authmode = s_cfg.wifi_pass[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err == ESP_OK) err = esp_wifi_set_config(WIFI_IF_STA, &wc);
    if (err == ESP_OK) err = esp_wifi_start();
    /* No power save: a command on MQTT gets to the rig with no delay. */
    if (err == ESP_OK) esp_wifi_set_ps(WIFI_PS_NONE);
    if (err == ESP_OK) ESP_LOGI(TAG, "wifi started, ssid '%s'", s_cfg.ssid);
    return err;
}

static void sntp_start(void)
{
    setenv("TZ", "UTC0", 1);
    tzset();
    esp_sntp_config_t sc = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    if (esp_netif_sntp_init(&sc) != ESP_OK) ESP_LOGE(TAG, "sntp init failed");
}

/* ------------------------------------------------------------------- MQTT */

static void mqtt_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    esp_mqtt_event_handle_t e = data;
    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "mqtt up");
        esp_mqtt_client_subscribe(s_client, TOPIC_CMD, 1);
        esp_mqtt_client_publish(s_client, TOPIC_ONLINE, "true", 0, 1, 1);
        s_mqtt_up = true;
        /* rig_ctl then publishes rig/status (retained). */
        (void)rig_console_post("status");
        break;
    case MQTT_EVENT_DISCONNECTED:
        if (s_mqtt_up) ESP_LOGW(TAG, "mqtt down");
        s_mqtt_up = false;
        break;
    case MQTT_EVENT_DATA: {
        /* One command line in one message. A longer message is ignored. */
        if (e->topic_len != (int)strlen(TOPIC_CMD) ||
            strncmp(e->topic, TOPIC_CMD, (size_t)e->topic_len) != 0) break;
        char line[RIG_LINE_LEN];
        if (e->current_data_offset != 0 || e->data_len != e->total_data_len ||
            e->data_len >= (int)sizeof line) {
            ESP_LOGW(TAG, "rig/cmd: the message is too long");
            break;
        }
        memcpy(line, e->data, (size_t)e->data_len);
        line[e->data_len] = '\0';
        (void)rig_console_post(line);
        break;
    }
    default:
        break;
    }
}

static void pub_task(void *pv)
{
    (void)pv;
    static pub_msg_t m;   /* only this task uses it */
    for (;;) {
        /* While MQTT is down, the records stay in the queue. Thus a record
         * from before the first connection (for example the interrupted_run
         * event at boot) gets to the broker when the connection comes up. */
        if (!s_mqtt_up) {
            vTaskDelay(pdMS_TO_TICKS(PUB_WAIT_MS));
            continue;
        }
        if (xQueueReceive(s_pub_q, &m, pdMS_TO_TICKS(PUB_WAIT_MS)) != pdTRUE) continue;
        /* This call can wait for the network. Only this task waits. If the
         * connection goes down during the call, this record is lost. */
        esp_mqtt_client_publish(s_client, m.topic, m.json, 0, m.qos, m.retain);
    }
}

static esp_err_t mqtt_start(void)
{
    s_pub_q = xQueueCreate(PUB_DEPTH, sizeof(pub_msg_t));
    if (s_pub_q == NULL) return ESP_ERR_NO_MEM;
    const esp_mqtt_client_config_t mc = {
        .broker.address.uri = s_cfg.uri,
        .credentials = {
            .username  = s_cfg.user[0] ? s_cfg.user : NULL,
            .client_id = CLIENT_ID,
            .authentication.password = s_cfg.mqtt_pass[0] ? s_cfg.mqtt_pass : NULL,
        },
        .session = {
            .keepalive = 30,
            .last_will = { .topic = TOPIC_ONLINE, .msg = "false", .qos = 1, .retain = 1 },
        },
        /* A slow broker must not use all the memory. */
        .outbox.limit = 16 * 1024,
    };
    s_client = esp_mqtt_client_init(&mc);
    if (s_client == NULL) return ESP_FAIL;
    esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID, mqtt_event, NULL);
    if (xTaskCreate(pub_task, "rig_mqtt_tx", 4096, NULL, 3, NULL) != pdPASS)
        return ESP_ERR_NO_MEM;
    esp_err_t err = esp_mqtt_client_start(s_client);
    if (err == ESP_OK) ESP_LOGI(TAG, "mqtt started, %s user '%s'", s_cfg.uri, s_cfg.user);
    return err;
}

/* ------------------------------------------------------------------ ports */

esp_err_t rig_net_init(const rig_net_cfg_t *cfg)
{
    s_cfg = *cfg;
    if (s_cfg.ssid[0] == '\0') {
        ESP_LOGW(TAG, "no wifi settings: use the serial command wifi");
        return ESP_OK;
    }
    esp_err_t err = wifi_start();
    if (err != ESP_OK) return err;
    sntp_start();
    if (s_cfg.uri[0] == '\0') {
        ESP_LOGW(TAG, "no mqtt settings: use the serial command mqtt");
        return ESP_OK;
    }
    return mqtt_start();
}

bool rig_net_publish(const rig_record_t *rec, uint8_t qos, bool retain)
{
    if (s_pub_q == NULL) return false;   /* no MQTT settings */
    pub_msg_t m = { .qos = qos, .retain = retain };
    if (rig_record_topic(rec, m.topic, sizeof m.topic) < 0) return false;
    if (rig_record_json(rec, m.json, sizeof m.json) < 0) return false;
    return xQueueSend(s_pub_q, &m, 0) == pdTRUE;
}

void rig_net_print_state(void)
{
    char wifi[64] = "wifi off";
    if (s_netif != NULL) {
        esp_netif_ip_info_t ip;
        wifi_ap_record_t ap;
        if (s_wifi_up && esp_netif_get_ip_info(s_netif, &ip) == ESP_OK &&
            esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
            snprintf(wifi, sizeof wifi, "wifi up, ip " IPSTR ", rssi %d", IP2STR(&ip.ip), ap.rssi);
        } else {
            snprintf(wifi, sizeof wifi, "wifi down");
        }
    }
    const char *mqtt = s_client == NULL ? "mqtt off" : s_mqtt_up ? "mqtt up" : "mqtt down";

    char when[32] = "time not set";
    time_t now = time(NULL);
    if (now > TIME_VALID) {
        struct tm t;
        gmtime_r(&now, &t);
        strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%SZ", &t);
    }

    /* The saved settings: they can be newer than the settings at boot. */
    rig_net_cfg_t saved;
    rig_store_load_net(&saved);
    char desc[200];
    if (rig_net_describe(&saved, desc, sizeof desc) < 0) snprintf(desc, sizeof desc, "(too long)");

    printf("rig: net: %s; %s; %s; saved: %s\n", wifi, mqtt, when, desc);
}
