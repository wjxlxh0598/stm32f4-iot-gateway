#include "gateway_ring.h"

void gw_ring_init(gw_ring_t *ring) {
    if (ring == NULL) return;
    ring->head = 0u;
    ring->tail = 0u;
    ring->dropped_bytes = 0u;
}

size_t gw_ring_write_isr(gw_ring_t *ring, const uint8_t *data, size_t length) {
    if (ring == NULL || data == NULL) return 0u;
    size_t written = 0u;
    for (size_t i = 0u; i < length; ++i) {
        const uint16_t next = (uint16_t)((ring->head + 1u) % GW_RING_CAPACITY);
        if (next == ring->tail) {
            ring->dropped_bytes += (uint32_t)(length - i);
            break;
        }
        ring->bytes[ring->head] = data[i];
        ring->head = next;
        ++written;
    }
    return written;
}

bool gw_ring_read(gw_ring_t *ring, uint8_t *value) {
    if (ring == NULL || value == NULL || ring->tail == ring->head) return false;
    *value = ring->bytes[ring->tail];
    ring->tail = (uint16_t)((ring->tail + 1u) % GW_RING_CAPACITY);
    return true;
}

size_t gw_ring_available(const gw_ring_t *ring) {
    if (ring == NULL) return 0u;
    if (ring->head >= ring->tail) return (size_t)(ring->head - ring->tail);
    return (size_t)GW_RING_CAPACITY - ring->tail + ring->head;
}
