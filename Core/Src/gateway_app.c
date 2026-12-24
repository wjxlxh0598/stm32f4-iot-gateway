#include "gateway_app.h"
#include "gateway_config.h"
#include "board_port.h"
#include "modbus_rtu.h"
#include "pid_incremental.h"
#include "mqtt_backoff.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include <stdio.h>
#include <string.h>

static gw_ring_t s_rx_ring;
static QueueHandle_t s_sample_queue;
static QueueHandle_t s_event_queue;
static QueueHandle_t s_rx_frame_lengths;
static gateway_sample_t s_latest;
static uint32_t s_online_nodes;
static uint32_t s_error_count;
static uint32_t s_sequence;
static volatile uint8_t s_expected_address;
static pid_incremental_t s_fan_pid;
static mqtt_backoff_t s_mqtt_backoff;

static void acquisition_task(void *argument);
static void protocol_task(void *argument);
static void cloud_task(void *argument);
static void display_task(void *argument);
static void monitor_task(void *argument);

static uint32_t next_sequence(void) {
    taskENTER_CRITICAL();
    const uint32_t value = ++s_sequence;
    taskEXIT_CRITICAL();
    return value;
}

static void publish_latest(const gateway_sample_t *sample) {
    taskENTER_CRITICAL();
    s_latest = *sample;
    taskEXIT_CRITICAL();
}

static gateway_sample_t snapshot_latest(void) {
    gateway_sample_t copy;
    taskENTER_CRITICAL();
    copy = s_latest;
    taskEXIT_CRITICAL();
    return copy;
}

void gateway_app_init(void) {
    gw_ring_init(&s_rx_ring);
    s_sample_queue = xQueueCreate(GW_TELEMETRY_QUEUE_DEPTH, sizeof(gateway_sample_t));
    s_event_queue = xQueueCreate(GW_EVENT_QUEUE_DEPTH, sizeof(gateway_event_t));
    s_rx_frame_lengths = xQueueCreate(8u, sizeof(uint16_t));
    configASSERT(s_sample_queue != NULL && s_event_queue != NULL && s_rx_frame_lengths != NULL);
    pid_incremental_init(&s_fan_pid, 1.4f, 0.06f, 0.1f, GW_FAN_PWM_MIN, GW_FAN_PWM_MAX, 0.0f);
    mqtt_backoff_init(&s_mqtt_backoff);
    configASSERT(xTaskCreate(acquisition_task, "acquire", 384, NULL, 3, NULL) == pdPASS);
    configASSERT(xTaskCreate(protocol_task, "modbus", 512, NULL, 4, NULL) == pdPASS);
    configASSERT(xTaskCreate(cloud_task, "cloud", 512, NULL, 2, NULL) == pdPASS);
    configASSERT(xTaskCreate(display_task, "display", 384, NULL, 1, NULL) == pdPASS);
    configASSERT(xTaskCreate(monitor_task, "monitor", 384, NULL, 3, NULL) == pdPASS);
}

void gateway_uart_idle_isr_bytes(const uint8_t *data, uint16_t length) {
    BaseType_t higher_priority_task_woken = pdFALSE;
    const uint16_t original_head = s_rx_ring.head;
    const size_t accepted = gw_ring_write_isr(&s_rx_ring, data, length);
    if (accepted != length || s_rx_frame_lengths == NULL ||
        xQueueSendFromISR(s_rx_frame_lengths, &length, &higher_priority_task_woken) != pdPASS) {
        s_rx_ring.head = original_head;
        s_rx_ring.dropped_bytes += (uint32_t)accepted;
    }
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

gw_ring_t *gateway_modbus_rx_ring(void) { return &s_rx_ring; }
uint32_t gateway_rx_dropped_bytes(void) { return s_rx_ring.dropped_bytes; }

static void post_event(gateway_event_type_t type, uint8_t address, int32_t value) {
    gateway_event_t event = { .type = type, .node_address = address, .value = value, .at_ms = xTaskGetTickCount() * portTICK_PERIOD_MS };
    (void)xQueueSend(s_event_queue, &event, 0);
}

static void acquisition_task(void *argument) {
    (void)argument;
    TickType_t last_wake = xTaskGetTickCount();
    uint8_t address = 1u;
    for (;;) {
        gateway_sample_t local = {0};
        if (board_sensor_read_local(&local)) {
            local.node_address = 0u;
            local.sampled_at_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
            local.sequence = next_sequence();
            local.valid = 1u;
            (void)xQueueSend(s_sample_queue, &local, 0);
        }
        s_expected_address = address;
        if (!board_modbus_start_read(address, GW_MODBUS_START_REGISTER, GW_MODBUS_REGISTER_COUNT))
            post_event(GW_EVENT_NODE_TIMEOUT, address, 0);
        address = (uint8_t)(address >= GW_NODE_COUNT ? 1u : address + 1u);
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(GW_SAMPLE_PERIOD_MS));
    }
}

static void protocol_task(void *argument) {
    (void)argument;
    uint8_t frame[MODBUS_MAX_FRAME];
    uint16_t frame_length = 0u;
    for (;;) {
        if (xQueueReceive(s_rx_frame_lengths, &frame_length, portMAX_DELAY) != pdPASS) continue;
        size_t stored = 0u;
        size_t received = 0u;
        uint8_t byte;
        while (received < frame_length && gw_ring_read(&s_rx_ring, &byte)) {
            if (stored < sizeof(frame)) frame[stored++] = byte;
            ++received;
        }
        if (received == frame_length && stored == frame_length && stored >= 5u) {
            const uint8_t address = s_expected_address;
            modbus_response_t response;
            const modbus_status_t status = modbus_parse_read_response(frame, used, address, GW_MODBUS_FUNCTION, &response);
            if (status == MODBUS_OK && response.count >= 4u) {
                gateway_sample_t sample = {
                    .node_address = response.address,
                    .temperature_centi_c = response.registers[0],
                    .humidity_centi_percent = response.registers[1],
                    .illuminance_lux = response.registers[2],
                    .supply_mv = response.registers[3],
                    .sampled_at_ms = xTaskGetTickCount() * portTICK_PERIOD_MS,
                    .sequence = next_sequence(),
                    .valid = 1u,
                };
                (void)xQueueSend(s_sample_queue, &sample, 0);
            } else {
                post_event(status == MODBUS_ERR_CRC ? GW_EVENT_CRC_ERROR : GW_EVENT_NODE_TIMEOUT, address, status);
            }
        } else post_event(GW_EVENT_NODE_TIMEOUT, 0u, MODBUS_ERR_LENGTH);
    }
}

static void cloud_task(void *argument) {
    (void)argument;
    gateway_sample_t sample;
    char payload[192];
    for (;;) {
        if (xQueueReceive(s_sample_queue, &sample, pdMS_TO_TICKS(250)) == pdPASS) {
            publish_latest(&sample);
            const int length = snprintf(payload, sizeof(payload),
                "{\"node\":%u,\"temp_c\":%.2f,\"humidity_pct\":%.2f,\"lux\":%u,\"supply_mv\":%u,\"seq\":%lu}",
                sample.node_address, sample.temperature_centi_c / 100.0,
                sample.humidity_centi_percent / 100.0, sample.illuminance_lux,
                sample.supply_mv, (unsigned long)sample.sequence);
            if (length > 0 && (size_t)length < sizeof(payload) && board_modem_is_connected()) {
                (void)board_modem_publish_json("gateway/telemetry", payload, (size_t)length);
            }
        }
        const uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (board_modem_is_connected()) {
            if (!s_mqtt_backoff.connected) mqtt_backoff_connected(&s_mqtt_backoff);
        } else {
            if (s_mqtt_backoff.connected) mqtt_backoff_disconnected(&s_mqtt_backoff, now);
            if (mqtt_backoff_due(&s_mqtt_backoff, now)) {
                if (board_modem_connect_mqtt()) mqtt_backoff_connected(&s_mqtt_backoff);
                else mqtt_backoff_disconnected(&s_mqtt_backoff, now);
            }
        }
    }
}

static void display_task(void *argument) {
    (void)argument;
    for (;;) {
        const gateway_sample_t latest = snapshot_latest();
        board_display_render(&latest, s_online_nodes, s_error_count);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

static void monitor_task(void *argument) {
    (void)argument;
    gateway_event_t event;
    for (;;) {
        const gateway_sample_t latest = snapshot_latest();
        const float temperature = latest.temperature_centi_c / 100.0f;
        const float fan = pid_incremental_update(&s_fan_pid, GW_TEMPERATURE_SETPOINT_C, temperature);
        board_fan_set_percent(fan);
        board_relay_set(temperature >= 45.0f);
        if (temperature >= 45.0f) post_event(GW_EVENT_OVERTEMP, latest.node_address, (int32_t)temperature);
        if (xQueueReceive(s_event_queue, &event, 0) == pdPASS) {
            ++s_error_count;
            char line[128];
            const int length = snprintf(line, sizeof(line), "%lu,%u,%u,%ld\r\n",
                (unsigned long)event.at_ms, (unsigned)event.type, (unsigned)event.node_address, (long)event.value);
            if (length > 0 && (size_t)length < sizeof(line)) board_fatfs_append_line(line, (size_t)length);
        }
        board_iwdg_feed();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
