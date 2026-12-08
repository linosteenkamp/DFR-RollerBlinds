/**
 * @file rig_console.c
 * @brief The serial console of the test rig (USB-Serial-JTAG). It reads
 *        command lines and writes the published records. No decisions.
 */
#include "rig_console.h"

#include <stdio.h>
#include <string.h>

#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "rig_cmd.h"
#include "rig_event.h"
#include "rig_net.h"
#include "rig_net_cfg.h"
#include "rig_store.h"

static const char *TAG = "RIG_CON";

#define OUT_LINE_LEN 840   /* the topic and PUB_JSON_LEN of rig_net.c, and LF */
#define OUT_DEPTH    16

static QueueHandle_t s_cmd_q;
static QueueHandle_t s_out_q;   /* items: char[OUT_LINE_LEN] */

bool rig_console_post(const char *line)
{
    rig_event_t ev = { 0 };
    rig_cmd_t cmd;
    switch (rig_cmd_parse(line, &cmd, ev.error)) {
    case RIG_PARSE_EMPTY:
        return true;
    case RIG_PARSE_OK:
        ev.type = RIG_EVT_CMD;
        ev.cmd  = cmd;
        break;
    case RIG_PARSE_ERROR:
        ev.type = RIG_EVT_BAD_CMD;   /* ev.error has the message */
        break;
    }
    if (s_cmd_q == NULL) return false;
    return xQueueSend(s_cmd_q, &ev, 0) == pdTRUE;
}

/* The serial-only network commands. They do not go to the dispatcher, so
 * that a password is never in a queue item or in a record. Returns false
 * when the line is not a network command. */
static bool network_command(const char *line)
{
    static rig_net_cfg_t c;   /* only the reader task uses it */
    char err[RIG_NET_ERR_LEN];
    esp_err_t e;
    switch (rig_net_parse(line, &c, err)) {
    case RIG_NET_NONE:
        return false;
    case RIG_NET_WIFI:
        e = rig_store_save_wifi(c.ssid, c.wifi_pass);
        if (e == ESP_OK) printf("rig: wifi saved, ssid '%s'. Reset the rig to use it.\n", c.ssid);
        else             printf("rig: wifi not saved (%s)\n", esp_err_to_name(e));
        break;
    case RIG_NET_MQTT:
        e = rig_store_save_mqtt(c.uri, c.user, c.mqtt_pass);
        if (e == ESP_OK) printf("rig: mqtt saved, %s user '%s'. Reset the rig to use it.\n", c.uri, c.user);
        else             printf("rig: mqtt not saved (%s)\n", esp_err_to_name(e));
        break;
    case RIG_NET_SHOW:
        rig_net_print_state();
        break;
    case RIG_NET_ERROR:
        printf("rig: %s\n", err);
        break;
    }
    /* Remove the password from the memory. */
    memset(&c, 0, sizeof c);
    return true;
}

static void post_line(const char *line)
{
    if (network_command(line)) return;
    if (!rig_console_post(line)) {
        /* This task is not the dispatcher, so it can write here. */
        printf("rig: the queue is full, the command was not sent\n");
    }
}

static void reader_task(void *pv)
{
    (void)pv;
    static rig_line_t line;   /* only this task uses it */
    rig_line_reset(&line);
    for (;;) {
        int c = fgetc(stdin);
        if (c == EOF) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        if (rig_line_add(&line, (char)c)) post_line(line.buf);
    }
}

static void writer_task(void *pv)
{
    (void)pv;
    char line[OUT_LINE_LEN];
    for (;;) {
        if (xQueueReceive(s_out_q, line, portMAX_DELAY) == pdTRUE) {
            fputs(line, stdout);
            fflush(stdout);
        }
    }
}

bool rig_console_publish(const rig_record_t *rec, uint8_t qos, bool retain)
{
    (void)qos;
    (void)retain;
    /* One buffer: "<topic> ", then the JSON, then LF. */
    char line[OUT_LINE_LEN];
    int t = rig_record_topic(rec, line, sizeof line - 1);
    if (t < 0) return false;
    line[t++] = ' ';
    int j = rig_record_json(rec, line + t, sizeof line - (size_t)t - 1);
    if (j < 0) return false;
    line[t + j]     = '\n';
    line[t + j + 1] = '\0';
    return xQueueSend(s_out_q, line, 0) == pdTRUE;
}

esp_err_t rig_console_init(QueueHandle_t cmd_q)
{
    s_cmd_q = cmd_q;
    s_out_q = xQueueCreate(OUT_DEPTH, OUT_LINE_LEN);
    if (s_out_q == NULL) return ESP_ERR_NO_MEM;

    usb_serial_jtag_driver_config_t cfg = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    esp_err_t err = usb_serial_jtag_driver_install(&cfg);
    if (err != ESP_OK) return err;
    /* With the driver, a read waits for data. The reader task finds CR
     * and LF itself, so the VFS must not change them. */
    usb_serial_jtag_vfs_set_rx_line_endings(ESP_LINE_ENDINGS_LF);
    usb_serial_jtag_vfs_use_driver();
    setvbuf(stdin, NULL, _IONBF, 0);

    if (xTaskCreate(reader_task, "rig_con_rx", 4096, NULL, 4, NULL) != pdPASS)
        return ESP_ERR_NO_MEM;
    if (xTaskCreate(writer_task, "rig_con_tx", 3072, NULL, 3, NULL) != pdPASS)
        return ESP_ERR_NO_MEM;
    ESP_LOGI(TAG, "ready");
    return ESP_OK;
}
