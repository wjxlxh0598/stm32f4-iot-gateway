#include "sensor_drivers.h"

#define SENSOR_TIMEOUT_MS 100u

uint8_t sht30_crc8(const uint8_t *data, uint8_t length) {
    uint8_t crc = 0xFFu;
    for (uint8_t i = 0u; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) crc = (crc & 0x80u) ? (uint8_t)((crc << 1u) ^ 0x31u) : (uint8_t)(crc << 1u);
    }
    return crc;
}

bool sht30_read(sensor_bus_t *bus, float *temperature_c, float *humidity_percent) {
    if (bus == NULL || bus->i2c == NULL || temperature_c == NULL || humidity_percent == NULL) return false;
    const uint8_t command[2] = {0x24u, 0x00u}; /* high repeatability, clock stretching disabled */
    uint8_t data[6];
    if (HAL_I2C_Master_Transmit(bus->i2c, bus->sht30_address, (uint8_t *)command, sizeof(command), SENSOR_TIMEOUT_MS) != HAL_OK) return false;
    HAL_Delay(20u);
    if (HAL_I2C_Master_Receive(bus->i2c, bus->sht30_address, data, sizeof(data), SENSOR_TIMEOUT_MS) != HAL_OK) return false;
    if (sht30_crc8(&data[0], 2u) != data[2] || sht30_crc8(&data[3], 2u) != data[5]) return false;
    const uint16_t raw_t = (uint16_t)(((uint16_t)data[0] << 8u) | data[1]);
    const uint16_t raw_h = (uint16_t)(((uint16_t)data[3] << 8u) | data[4]);
    *temperature_c = -45.0f + 175.0f * ((float)raw_t / 65535.0f);
    *humidity_percent = 100.0f * ((float)raw_h / 65535.0f);
    return true;
}

bool bh1750_start(sensor_bus_t *bus) {
    if (bus == NULL || bus->i2c == NULL) return false;
    const uint8_t command = 0x10u; /* continuous high-resolution mode */
    return HAL_I2C_Master_Transmit(bus->i2c, bus->bh1750_address, (uint8_t *)&command, 1u, SENSOR_TIMEOUT_MS) == HAL_OK;
}

bool bh1750_read_lux(sensor_bus_t *bus, uint16_t *lux) {
    if (bus == NULL || bus->i2c == NULL || lux == NULL) return false;
    uint8_t data[2];
    if (HAL_I2C_Master_Receive(bus->i2c, bus->bh1750_address, data, sizeof(data), SENSOR_TIMEOUT_MS) != HAL_OK) return false;
    const uint16_t raw = (uint16_t)(((uint16_t)data[0] << 8u) | data[1]);
    *lux = (uint16_t)(raw / 1.2f);
    return true;
}
