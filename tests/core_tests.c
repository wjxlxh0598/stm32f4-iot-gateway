#include "gateway_ring.h"
#include "modbus_rtu.h"
#include "mqtt_backoff.h"
#include "pid_incremental.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_modbus_crc_and_request(void) {
    const uint8_t known[] = {0x01u, 0x03u, 0x00u, 0x00u, 0x00u, 0x0Au};
    assert(modbus_crc16(known, sizeof(known)) == 0xCDC5u);
    uint8_t frame[8];
    assert(modbus_build_read_request(1u, 0x03u, 0u, 10u, frame, sizeof(frame)) == 8u);
    assert(memcmp(frame, "\x01\x03\x00\x00\x00\x0A\xC5\xCD", 8u) == 0);
}

static void test_modbus_response_validation(void) {
    uint8_t frame[] = {0x07u, 0x03u, 0x08u, 0x00u, 0x64u, 0x01u, 0x2Cu, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u};
    const uint16_t crc = modbus_crc16(frame, sizeof(frame) - 2u);
    frame[sizeof(frame) - 2u] = (uint8_t)crc; frame[sizeof(frame) - 1u] = (uint8_t)(crc >> 8u);
    modbus_response_t response;
    assert(modbus_parse_read_response(frame, sizeof(frame), 7u, 0x03u, &response) == MODBUS_OK);
    assert(response.count == 4u && response.registers[0] == 100u && response.registers[1] == 300u);
    frame[4] ^= 1u;
    assert(modbus_parse_read_response(frame, sizeof(frame), 7u, 0x03u, &response) == MODBUS_ERR_CRC);
}

static void test_ring_wrap_and_overflow(void) {
    gw_ring_t ring; gw_ring_init(&ring);
    uint8_t input[GW_RING_CAPACITY];
    memset(input, 0xA5, sizeof(input));
    assert(gw_ring_write_isr(&ring, input, sizeof(input)) == GW_RING_CAPACITY - 1u);
    assert(gw_ring_available(&ring) == GW_RING_CAPACITY - 1u);
    assert(ring.dropped_bytes == 1u);
    uint8_t value;
    for (size_t i = 0u; i < GW_RING_CAPACITY - 1u; ++i) assert(gw_ring_read(&ring, &value) && value == 0xA5u);
    assert(!gw_ring_read(&ring, &value));
}

static void test_pid_limits(void) {
    pid_incremental_t pid;
    pid_incremental_init(&pid, 2.0f, 0.5f, 0.0f, 0.0f, 100.0f, 0.0f);
    assert(pid_incremental_update(&pid, 30.0f, 20.0f) > 0.0f);
    for (unsigned i = 0; i < 100u; ++i) (void)pid_incremental_update(&pid, 100.0f, 0.0f);
    assert(pid.output == 100.0f);
    for (unsigned i = 0; i < 100u; ++i) (void)pid_incremental_update(&pid, -100.0f, 100.0f);
    assert(pid.output == 0.0f);
}

static void test_mqtt_backoff(void) {
    mqtt_backoff_t state; mqtt_backoff_init(&state);
    assert(mqtt_backoff_due(&state, 0u));
    mqtt_backoff_disconnected(&state, 100u);
    assert(!mqtt_backoff_due(&state, 1099u));
    assert(mqtt_backoff_due(&state, 1100u));
    mqtt_backoff_disconnected(&state, 2000u);
    assert(!mqtt_backoff_due(&state, 3999u));
    assert(mqtt_backoff_due(&state, 4000u));
    mqtt_backoff_connected(&state);
    assert(!mqtt_backoff_due(&state, 5000u));
}

int main(void) {
    test_modbus_crc_and_request();
    test_modbus_response_validation();
    test_ring_wrap_and_overflow();
    test_pid_limits();
    test_mqtt_backoff();
    puts("5 core test groups passed");
    return 0;
}
