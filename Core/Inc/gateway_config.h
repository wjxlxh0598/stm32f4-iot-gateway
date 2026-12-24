#ifndef GATEWAY_CONFIG_H
#define GATEWAY_CONFIG_H

#define GW_NODE_COUNT 24u
#define GW_SAMPLE_PERIOD_MS 100u /* Target configuration only; verify on hardware. */
#define GW_TELEMETRY_QUEUE_DEPTH 16u
#define GW_EVENT_QUEUE_DEPTH 8u
#define GW_MODBUS_FUNCTION 0x03u
#define GW_MODBUS_START_REGISTER 0x0000u
#define GW_MODBUS_REGISTER_COUNT 4u
#define GW_FAN_PWM_MIN 0.0f
#define GW_FAN_PWM_MAX 100.0f
#define GW_TEMPERATURE_SETPOINT_C 32.0f

#endif
