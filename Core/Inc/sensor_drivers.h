#ifndef SENSOR_DRIVERS_H
#define SENSOR_DRIVERS_H

#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    I2C_HandleTypeDef *i2c;
    uint16_t sht30_address;
    uint16_t bh1750_address;
} sensor_bus_t;

bool sht30_read(sensor_bus_t *bus, float *temperature_c, float *humidity_percent);
bool bh1750_start(sensor_bus_t *bus);
bool bh1750_read_lux(sensor_bus_t *bus, uint16_t *lux);
uint8_t sht30_crc8(const uint8_t *data, uint8_t length);

#endif
