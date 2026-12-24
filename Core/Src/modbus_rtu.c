#include "modbus_rtu.h"

uint16_t modbus_crc16(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFFu;
    if (data == NULL) return crc;
    for (size_t i = 0u; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            crc = (crc & 1u) ? (uint16_t)((crc >> 1u) ^ 0xA001u) : (uint16_t)(crc >> 1u);
        }
    }
    return crc;
}

static void write_u16_be(uint8_t *target, uint16_t value) {
    target[0] = (uint8_t)(value >> 8u);
    target[1] = (uint8_t)(value & 0xFFu);
}

size_t modbus_build_read_request(uint8_t address, uint8_t function, uint16_t start,
                                 uint16_t count, uint8_t *out, size_t capacity) {
    if (out == NULL || capacity < 8u || address == 0u || address > 247u ||
        (function != 0x03u && function != 0x04u) || count == 0u || count > MODBUS_MAX_REGISTERS) return 0u;
    out[0] = address;
    out[1] = function;
    write_u16_be(&out[2], start);
    write_u16_be(&out[4], count);
    const uint16_t crc = modbus_crc16(out, 6u);
    out[6] = (uint8_t)(crc & 0xFFu);
    out[7] = (uint8_t)(crc >> 8u);
    return 8u;
}

modbus_status_t modbus_parse_read_response(const uint8_t *frame, size_t length,
                                           uint8_t expected_address, uint8_t expected_function,
                                           modbus_response_t *out) {
    if (frame == NULL || out == NULL) return MODBUS_ERR_ARGUMENT;
    if (length < 5u || length > MODBUS_MAX_FRAME) return MODBUS_ERR_LENGTH;
    const uint16_t received_crc = (uint16_t)frame[length - 2u] | ((uint16_t)frame[length - 1u] << 8u);
    if (modbus_crc16(frame, length - 2u) != received_crc) return MODBUS_ERR_CRC;
    if (frame[0] != expected_address) return MODBUS_ERR_ADDRESS;
    if ((frame[1] & 0x80u) != 0u) {
        if (frame[1] != (uint8_t)(expected_function | 0x80u) || length != 5u) return MODBUS_ERR_FUNCTION;
        out->address = frame[0]; out->function = expected_function; out->count = 0u;
        out->exception_code = frame[2];
        return MODBUS_ERR_EXCEPTION;
    }
    if (frame[1] != expected_function) return MODBUS_ERR_FUNCTION;
    const uint8_t byte_count = frame[2];
    if ((byte_count % 2u) != 0u || byte_count / 2u > MODBUS_MAX_REGISTERS || length != (size_t)byte_count + 5u)
        return MODBUS_ERR_LENGTH;
    out->address = frame[0]; out->function = frame[1]; out->count = (uint8_t)(byte_count / 2u);
    out->exception_code = 0u;
    for (uint8_t i = 0u; i < out->count; ++i) {
        out->registers[i] = (uint16_t)(((uint16_t)frame[3u + i * 2u] << 8u) | frame[4u + i * 2u]);
    }
    return MODBUS_OK;
}
