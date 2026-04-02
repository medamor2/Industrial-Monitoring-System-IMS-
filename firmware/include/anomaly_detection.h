// Anomaly detection module for predictive maintenance

#ifndef ANOMALY_DETECTION_H
#define ANOMALY_DETECTION_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef struct SensorDataPacket SensorDataPacket;

typedef struct {
    uint32_t timestamp;
    uint8_t anomaly_type;
    float sensor_value;
    float threshold_value;
    const char *description;
} AnomalyAlert;

bool AnomalyDetection_Init(void);
int AnomalyDetection_Analyze(const SensorDataPacket *data, uint8_t *anomalies, AnomalyAlert *alert);
bool AnomalyDetection_CheckTemperature(float temperature, uint8_t *anomaly_flags);
bool AnomalyDetection_CheckHumidity(float humidity, uint8_t *anomaly_flags);
bool AnomalyDetection_CheckVibration(float vibration_magnitude, uint8_t *anomaly_flags);
bool AnomalyDetection_SetThreshold(uint8_t param_id, float value);
float AnomalyDetection_GetThreshold(uint8_t param_id);
float AnomalyDetection_GetTrendMean(void);
float AnomalyDetection_GetTrendStdDev(void);
void AnomalyDetection_Reset(void);

#endif // ANOMALY_DETECTION_H
