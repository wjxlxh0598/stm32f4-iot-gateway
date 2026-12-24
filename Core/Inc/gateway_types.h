#ifndef GATEWAY_TYPES_H
#define GATEWAY_TYPES_H

#include <stdint.h>

typedef struct {
    uint8_t node_address;
    uint16_t temperature_centi_c;
    uint16_t humidity_centi_percent;
    uint16_t illuminance_lux;
    uint16_t supply_mv;
    uint32_t sampled_at_ms;
    uint32_t sequence;
    uint8_t valid;
} gateway_sample_t;

typedef enum { GW_EVENT_NODE_TIMEOUT = 1, GW_EVENT_CRC_ERROR, GW_EVENT_OVERTEMP, GW_EVENT_STORAGE_ERROR, GW_EVENT_MODEM_ERROR } gateway_event_type_t;
typedef struct { gateway_event_type_t type; uint8_t node_address; int32_t value; uint32_t at_ms; } gateway_event_t;

#endif
