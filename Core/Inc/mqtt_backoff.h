#ifndef MQTT_BACKOFF_H
#define MQTT_BACKOFF_H

#include <stdbool.h>
#include <stdint.h>

typedef struct { uint32_t attempt; uint32_t next_attempt_ms; bool connected; } mqtt_backoff_t;
void mqtt_backoff_init(mqtt_backoff_t *state);
void mqtt_backoff_connected(mqtt_backoff_t *state);
void mqtt_backoff_disconnected(mqtt_backoff_t *state, uint32_t now_ms);
bool mqtt_backoff_due(const mqtt_backoff_t *state, uint32_t now_ms);

#endif
