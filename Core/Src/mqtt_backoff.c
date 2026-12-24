#include "mqtt_backoff.h"

static uint32_t delay_for_attempt(uint32_t attempt) {
    uint32_t delay = 1000u;
    while (attempt > 0u && delay < 60000u) { delay = delay > 30000u ? 60000u : delay * 2u; --attempt; }
    return delay;
}

void mqtt_backoff_init(mqtt_backoff_t *state) {
    if (state == 0) return;
    state->attempt = 0u; state->next_attempt_ms = 0u; state->connected = false;
}

void mqtt_backoff_connected(mqtt_backoff_t *state) {
    if (state == 0) return;
    state->attempt = 0u; state->next_attempt_ms = 0u; state->connected = true;
}

void mqtt_backoff_disconnected(mqtt_backoff_t *state, uint32_t now_ms) {
    if (state == 0) return;
    state->connected = false;
    const uint32_t delay = delay_for_attempt(state->attempt);
    if (state->attempt < 16u) ++state->attempt;
    state->next_attempt_ms = now_ms + delay;
}

bool mqtt_backoff_due(const mqtt_backoff_t *state, uint32_t now_ms) {
    return state != 0 && !state->connected && (int32_t)(now_ms - state->next_attempt_ms) >= 0;
}
