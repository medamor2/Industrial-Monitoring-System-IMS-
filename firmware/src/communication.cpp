#include "communication.h"
#include "config.h"
#include <stdio.h>
#include <string.h>

#if ACTIVE_PLATFORM == PLATFORM_ESP32
#endif

typedef struct {
    char topic[128];
    char payload[512];
    uint16_t payload_len;
} MessageQueue_Item;

typedef struct {
    MessageQueue_Item items[ALERT_QUEUE_SIZE];
    uint16_t head;
    uint16_t tail;
    uint16_t count;
} MessageQueue;

static CommunicationStatus comm_status = COMM_STATUS_DISCONNECTED;
static uint16_t reconnect_attempts = 0;
static char last_error[256] = "";
static MessageQueue msg_queue = {0};
static bool module_initialized = false;

static bool _connect_wifi(void);
static bool _connect_mqtt(void);
static bool _mqtt_publish(const char *topic, const char *payload);
static void _queue_message(const char *topic, const char *payload);
static bool _process_queue(void);
static void _set_error(const char *error_msg);
static void _set_status(CommunicationStatus status);

bool Communication_Init(void)
{
    memset(&msg_queue, 0, sizeof(MessageQueue));
    comm_status = COMM_STATUS_DISCONNECTED;
    reconnect_attempts = 0;
    memset(last_error, 0, sizeof(last_error));

    _set_status(COMM_STATUS_WIFI_CONNECTING);
    if (_connect_wifi()) {
        _set_status(COMM_STATUS_MQTT_CONNECTING);
        if (_connect_mqtt()) {
            _set_status(COMM_STATUS_MQTT_CONNECTED);
            module_initialized = true;
            reconnect_attempts = 0;
            return true;
        }
    }

    _set_error("Failed to initialize communication");
    return false;
}

bool Communication_Deinit(void)
{
    module_initialized = false;
    _set_status(COMM_STATUS_DISCONNECTED);
    return true;
}

CommunicationStatus Communication_GetStatus(void)
{
    return comm_status;
}

bool Communication_IsMQTTConnected(void)
{
    return (comm_status == COMM_STATUS_MQTT_CONNECTED);
}

bool Communication_SendTelemetry(const SensorDataPacket *data)
{
    if (!data || !module_initialized) {
        _set_error("Telemetry send failed: module not initialized");
        return false;
    }

    char payload[512];
    int len = snprintf(
        payload, sizeof(payload),
        "{"
        "\"timestamp\":%u,"
        "\"temperature\":%.2f,"
        "\"humidity\":%.2f,"
        "\"vibration_x\":%.2f,"
        "\"vibration_y\":%.2f,"
        "\"vibration_z\":%.2f,"
        "\"mag\":%.2f,"
        "\"health\":0x%04x,"
        "\"anomalies\":0x%02x"
        "}",
        data->timestamp,
        data->temperature,
        data->humidity,
        data->accel_x,
        data->accel_y,
        data->accel_z,
        data->vibration_magnitude,
        data->sensor_health,
        data->anomaly_flags
    );

    if (len < 0 || len >= (int)sizeof(payload)) {
        _set_error("Payload too large for telemetry");
        return false;
    }

    if (Communication_IsMQTTConnected()) {
        return _mqtt_publish(MQTT_TELEMETRY_TOPIC, payload);
    } else {
        _queue_message(MQTT_TELEMETRY_TOPIC, payload);
        return true;
    }
}

bool Communication_SendAlert(const AnomalyAlert *alert)
{
    if (!alert || !module_initialized) {
        _set_error("Alert send failed: invalid data");
        return false;
    }

    char payload[512];
    int len = snprintf(
        payload, sizeof(payload),
        "{"
        "\"timestamp\":%u,"
        "\"type\":0x%02x,"
        "\"value\":%.2f,"
        "\"threshold\":%.2f,"
        "\"severity\":\"%s\""
        "}",
        alert->timestamp,
        alert->anomaly_type,
        alert->sensor_value,
        alert->threshold_value,
        (alert->anomaly_type >= ANOMALY_SENSOR_DHT_ERROR) ? "CRITICAL" : "WARNING"
    );

    if (len < 0 || len >= (int)sizeof(payload)) {
        _set_error("Payload too large for alert");
        return false;
    }

    if (Communication_IsMQTTConnected()) {
        return _mqtt_publish(MQTT_ALERT_TOPIC, payload);
    } else {
        _queue_message(MQTT_ALERT_TOPIC, payload);
        return true;
    }
}

bool Communication_PublishStatus(bool online)
{
    if (!module_initialized) {
        return false;
    }

    const char *status = online ? "online" : "offline";
    char payload[128];
    snprintf(payload, sizeof(payload), "{\"status\":\"%s\",\"timestamp\":%u}", status, 0);

    if (Communication_IsMQTTConnected()) {
        return _mqtt_publish(MQTT_STATUS_TOPIC, payload);
    } else {
        _queue_message(MQTT_STATUS_TOPIC, payload);
        return true;
    }
}

bool Communication_HandleKeepAlive(void)
{
    if (!module_initialized) {
        return false;
    }

    if (Communication_IsMQTTConnected()) {
        _process_queue();
        return true;
    } else if (reconnect_attempts < MAX_MQTT_RECONNECT_ATTEMPTS) {
        return Communication_Reconnect();
    }

    return false;
}

bool Communication_Reconnect(void)
{
    if (!module_initialized) {
        return false;
    }

    reconnect_attempts++;
    _set_status(COMM_STATUS_RECONNECTING);

    if (_connect_mqtt()) {
        _set_status(COMM_STATUS_MQTT_CONNECTED);
        reconnect_attempts = 0;
        return true;
    }

    _set_error("MQTT reconnection failed");
    return false;
}

uint16_t Communication_GetReconnectAttempts(void)
{
    return reconnect_attempts;
}

const char *Communication_GetLastError(void)
{
    return last_error;
}

bool Communication_Subscribe(const char *topic)
{
    if (!topic || !module_initialized) {
        return false;
    }

    return true;
}

uint16_t Communication_GetQueueSize(void)
{
    return msg_queue.count;
}

static bool _connect_wifi(void)
{
    return true;
}

static bool _connect_mqtt(void)
{
    return true;
}

static bool _mqtt_publish(const char *topic, const char *payload)
{
    if (!topic || !payload) {
        return false;
    }

    #if ENABLE_SERIAL_DEBUG
    printf("[MQTT] Publishing to %s: %s\n", topic, payload);
    #endif

    return true;
}

static void _queue_message(const char *topic, const char *payload)
{
    if (!topic || !payload || msg_queue.count >= ALERT_QUEUE_SIZE) {
        return;
    }

    MessageQueue_Item *item = &msg_queue.items[msg_queue.tail];
    strncpy(item->topic, topic, sizeof(item->topic) - 1);
    strncpy(item->payload, payload, sizeof(item->payload) - 1);
    item->payload_len = strlen(payload);

    msg_queue.tail = (msg_queue.tail + 1) % ALERT_QUEUE_SIZE;
    msg_queue.count++;
}

static bool _process_queue(void)
{
    if (msg_queue.count == 0 || !Communication_IsMQTTConnected()) {
        return false;
    }

    while (msg_queue.count > 0) {
        MessageQueue_Item *item = &msg_queue.items[msg_queue.head];
        if (!_mqtt_publish(item->topic, item->payload)) {
            return false;
        }
        msg_queue.head = (msg_queue.head + 1) % ALERT_QUEUE_SIZE;
        msg_queue.count--;
    }

    return true;
}

static void _set_error(const char *error_msg)
{
    if (error_msg) {
        strncpy(last_error, error_msg, sizeof(last_error) - 1);
    }
}

static void _set_status(CommunicationStatus status)
{
    comm_status = status;
}
