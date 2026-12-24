#ifndef GATEWAY_APP_H
#define GATEWAY_APP_H

#include <stdint.h>
#include "gateway_ring.h"

void gateway_app_init(void);
void gateway_uart_idle_isr_bytes(const uint8_t *data, uint16_t length);
/* Called by HAL_UARTEx_RxEventCallback; rearms circular/ReceiveToIdle DMA after copy. */
gw_ring_t *gateway_modbus_rx_ring(void);
uint32_t gateway_rx_dropped_bytes(void);

#endif
