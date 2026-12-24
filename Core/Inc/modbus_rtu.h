#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MODBUS_MAX_REGISTERS 32u
#define MODBUS_MAX_FRAME 80u

typedef enum {
    MODBUS_OK = 0,
    MODBUS_ERR_ARGUMENT,
    MODBUS_ERR_LENGTH,
    MODBUS_ERR_CRC,
    MODBUS_ERR_ADDRESS,
    MODBUS_ERR_FUNCTION,
    MODBUS_ERR_EXCEPTION,
    MODBUS_ERR_CAPACITY
} modbus_status_t;

typedef struct {
    uint8_t address;
    uint8_t function;
    uint8_t count;
    uint16_t registers[MODBUS_MAX_REGISTERS];
    uint8_t exception_code;
} modbus_response_t;

uint16_t modbus_crc16(const uint8_t *data, size_t length);
size_t modbus_build_read_request(uint8_t address, uint8_t function, uint16_t start,
                                 uint16_t count, uint8_t *out, size_t capacity);
modbus_status_t modbus_parse_read_response(const uint8_t *frame, size_t length,
                                           uint8_t expected_address, uint8_t expected_function,
                                           modbus_response_t *out);

#endif
