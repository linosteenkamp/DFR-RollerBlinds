/**
 * @file tmc_uart.c
 * @brief The single-wire UART to the TMC2209 (adapter). Refer to tmc_uart.h.
 */
#include "tmc_uart.h"

#include <string.h>

#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "tmc2209.h"

#define TMC_PORT     UART_NUM_1
#define TMC_ADDR     0          /* MS1 and MS2 on GND */
#define RX_BUF_LEN   256        /* the driver needs more than the FIFO (128) */
/* A timeout of 1 tick can end at once: the tick (10 ms at 100 Hz) can
 * come directly after the call. Thus each timeout is 2 ticks or more. */
#define MIN_TICKS(ms) (pdMS_TO_TICKS(ms) < 2 ? 2 : pdMS_TO_TICKS(ms))
#define ECHO_TIMEOUT  MIN_TICKS(20)
#define REPLY_TIMEOUT MIN_TICKS(20)

esp_err_t tmc_uart_init(int gpio_tx, int gpio_rx, uint32_t baud)
{
    const uart_config_t cfg = {
        .baud_rate  = (int)baud,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_driver_install(TMC_PORT, RX_BUF_LEN, 0, 0, NULL, 0);
    if (err != ESP_OK) return err;
    err = uart_param_config(TMC_PORT, &cfg);
    if (err != ESP_OK) return err;
    return uart_set_pin(TMC_PORT, gpio_tx, gpio_rx, UART_PIN_NO_CHANGE,
                        UART_PIN_NO_CHANGE);
}

/* Send the bytes and read their echo. */
static esp_err_t send(const uint8_t *buf, int len)
{
    uint8_t echo[TMC_WRITE_LEN];
    uart_flush_input(TMC_PORT);
    if (uart_write_bytes(TMC_PORT, buf, (size_t)len) != len) return ESP_FAIL;
    int n = uart_read_bytes(TMC_PORT, echo, (uint32_t)len, ECHO_TIMEOUT);
    if (n != len || memcmp(echo, buf, (size_t)len) != 0) return ESP_ERR_INVALID_RESPONSE;
    return ESP_OK;
}

esp_err_t tmc_uart_write(uint8_t reg, uint32_t value)
{
    uint8_t d[TMC_WRITE_LEN];
    tmc_write_datagram(TMC_ADDR, reg, value, d);
    return send(d, TMC_WRITE_LEN);
}

esp_err_t tmc_uart_read(uint8_t reg, uint32_t *value)
{
    uint8_t req[TMC_REQUEST_LEN];
    uint8_t rep[TMC_REPLY_LEN];
    tmc_read_request(TMC_ADDR, reg, req);
    esp_err_t err = send(req, TMC_REQUEST_LEN);
    if (err != ESP_OK) return err;
    int n = uart_read_bytes(TMC_PORT, rep, TMC_REPLY_LEN, REPLY_TIMEOUT);
    if (n <= 0) return ESP_ERR_TIMEOUT;
    if (n != TMC_REPLY_LEN || !tmc_parse_reply(rep, reg, value))
        return ESP_ERR_INVALID_RESPONSE;
    return ESP_OK;
}
