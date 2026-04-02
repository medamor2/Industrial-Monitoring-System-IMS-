// Communication module for WiFi/MQTT connectivity

#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "config.h"

typedef struct SensorDataPacket SensorDataPacket;
typedef struct AnomalyAlert AnomalyAlert;

typedef enum {
    COMM_STATUS_DISCONNECTED = 0,
    COMM_STATUS_WIFI_CONNECTING,
    COMM_STATUS_WIFI_CONNECTED,
    COMM_STATUS_MQTT_CONNECTING,
    COMM_STATUS_MQTT_CONNECTED,
    COMM_STATUS_ERROR,
    COMM_STATUS_RECONNECTING
} CommunicationStatus;

bool Communication_Init(void);
bool Communication_Deinit(void);
CommunicationStatus Communication_GetStatus(void);
bool Communication_IsMQTTConnected(void);
bool Communication_SendTelemetry(const SensorDataPacket *data);
bool Communication_SendAlert(const AnomalyAlert *alert);
bool Communication_PublishStatus(bool online);
bool Communication_HandleKeepAlive(void);
bool Communication_Reconnect(void);
uint16_t Communication_GetReconnectAttempts(void);
const char *Communication_GetLastError(void);
bool Communication_Subscribe(const char *topic);
uint16_t Communication_GetQueueSize(void);

#endif // COMMUNICATION_H
