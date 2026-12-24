#ifndef BOARD_PORT_H
#define BOARD_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "gateway_types.h"

/* Implement these functions in a board-specific STM32Cube HAL port. */
bool board_modbus_start_read(uint8_t address, uint16_t start, uint16_t count);
bool board_sensor_read_local(gateway_sample_t *sample);
bool board_modem_publish_json(const char *topic, const char *payload, size_t length);
bool board_modem_connect_mqtt(void);
bool board_modem_is_connected(void);
void board_display_render(const gateway_sample_t *latest, uint32_t online_nodes, uint32_t errors);
void board_fan_set_percent(float percent);
void board_relay_set(bool enabled);
void board_iwdg_feed(void);
void board_fatfs_append_line(const char *line, size_t length);
void board_signal_protocol_task_from_isr(void);
void board_rearm_uart_idle_dma(void);

#endif
