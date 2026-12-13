#ifndef TMC_UART_H
#define TMC_UART_H

/* The single-wire UART to the TMC2209 (adapter, no decisions). TX goes
 * through 1 kOhm to PDN_UART. RX connects directly to PDN_UART. Thus RX
 * also receives each byte that TX sends (the echo). The adapter reads the
 * echo and compares it with the bytes that it sent.
 *
 * Only the dispatcher task calls these functions (through rig_ports_t).
 * Each call blocks for a few milliseconds at most. */

#include <stdint.h>
#include "esp_err.h"

/* Install the UART driver on UART1. */
esp_err_t tmc_uart_init(int gpio_tx, int gpio_rx, uint32_t baud);

/* Write a register (address 0). ESP_ERR_INVALID_RESPONSE: the echo was
 * not correct (for example, the D0 wire is not connected). The TMC2209
 * does not reply to a write. Read IFCNT to make sure that it got it. */
esp_err_t tmc_uart_write(uint8_t reg, uint32_t value);

/* Read a register (address 0). ESP_ERR_TIMEOUT: no reply (for example,
 * no VM). ESP_ERR_INVALID_RESPONSE: a wrong echo or a wrong reply. */
esp_err_t tmc_uart_read(uint8_t reg, uint32_t *value);

#endif /* TMC_UART_H */
