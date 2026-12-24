#ifndef GATEWAY_RING_H
#define GATEWAY_RING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GW_RING_CAPACITY 512u

/* Single producer (UART ISR), single consumer (FreeRTOS task). One slot is reserved. */
typedef struct {
    uint8_t bytes[GW_RING_CAPACITY];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint32_t dropped_bytes;
} gw_ring_t;

void gw_ring_init(gw_ring_t *ring);
size_t gw_ring_write_isr(gw_ring_t *ring, const uint8_t *data, size_t length);
bool gw_ring_read(gw_ring_t *ring, uint8_t *value);
size_t gw_ring_available(const gw_ring_t *ring);

#endif
