// Sensor management interface for DHT22 and MPU6050

#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef struct SensorDataPacket SensorDataPacket;

bool SensorManager_Init(void);
bool SensorManager_Deinit(void);
bool SensorManager_ReadDHT22(float *temperature, float *humidity);
bool SensorManager_ReadMPU6050(float *accel_x, float *accel_y, float *accel_z);
float SensorManager_CalculateVibrationMagnitude(float accel_x, float accel_y, float accel_z);
bool SensorManager_CalibrateMPU6050(void);
uint16_t SensorManager_GetHealthStatus(void);
void SensorManager_ResetErrorCounters(void);
bool SensorManager_IsReady(void);

#endif // SENSOR_MANAGER_H
