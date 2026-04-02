#include "sensor_manager.h"
#include <math.h>
#include <string.h>

typedef struct {
    float temperature;
    float humidity;
    uint32_t last_read_time;
    uint8_t error_count;
    bool initialized;
} DHT22_Data;

typedef struct {
    float accel_x;
    float accel_y;
    float accel_z;
    float calib_x;
    float calib_y;
    float calib_z;
    uint32_t last_read_time;
    uint8_t error_count;
    bool initialized;
    bool calibrated;
} MPU6050_Data;

static DHT22_Data dht22_state = {0};
static MPU6050_Data mpu6050_state = {0};
static uint16_t sensor_health_flags = 0;

static bool _dht22_init(void);
static bool _dht22_read(void);
static bool _mpu6050_init(void);
static bool _mpu6050_read(void);
static bool _mpu6050_write_register(uint8_t reg, uint8_t value);
static uint8_t _mpu6050_read_register(uint8_t reg);
static void _update_health_status(void);

bool SensorManager_Init(void)
{
    memset(&dht22_state, 0, sizeof(DHT22_Data));
    memset(&mpu6050_state, 0, sizeof(MPU6050_Data));
    sensor_health_flags = 0;

    if (_dht22_init() && _mpu6050_init()) {
        sensor_health_flags |= SENSOR_HEALTH_DHT22_OK;
        sensor_health_flags |= SENSOR_HEALTH_MPU6050_OK;
        return true;
    }

    return false;
}

bool SensorManager_Deinit(void)
{
    dht22_state.initialized = false;
    mpu6050_state.initialized = false;
    sensor_health_flags = 0;
    return true;
}

bool SensorManager_ReadDHT22(float *temperature, float *humidity)
{
    if (!temperature || !humidity) {
        dht22_state.error_count++;
        return false;
    }

    if (!_dht22_read()) {
        dht22_state.error_count++;
        if (dht22_state.error_count > DHT22_ERROR_THRESHOLD) {
            sensor_health_flags &= ~SENSOR_HEALTH_DHT22_OK;
        }
        return false;
    }

    *temperature = dht22_state.temperature;
    *humidity = dht22_state.humidity;
    dht22_state.error_count = 0;
    sensor_health_flags |= SENSOR_HEALTH_DHT22_OK;

    return true;
}

bool SensorManager_ReadMPU6050(float *accel_x, float *accel_y, float *accel_z)
{
    if (!accel_x || !accel_y || !accel_z) {
        mpu6050_state.error_count++;
        return false;
    }

    if (!_mpu6050_read()) {
        mpu6050_state.error_count++;
        if (mpu6050_state.error_count > DHT22_ERROR_THRESHOLD) {
            sensor_health_flags &= ~SENSOR_HEALTH_MPU6050_OK;
        }
        return false;
    }

    *accel_x = mpu6050_state.accel_x - mpu6050_state.calib_x;
    *accel_y = mpu6050_state.accel_y - mpu6050_state.calib_y;
    *accel_z = mpu6050_state.accel_z - mpu6050_state.calib_z;
    mpu6050_state.error_count = 0;
    sensor_health_flags |= SENSOR_HEALTH_MPU6050_OK;

    return true;
}

float SensorManager_CalculateVibrationMagnitude(float accel_x, float accel_y, float accel_z)
{
    float magnitude = sqrtf((accel_x * accel_x) + (accel_y * accel_y) + (accel_z * accel_z));
    return magnitude;
}

bool SensorManager_CalibrateMPU6050(void)
{
    if (!mpu6050_state.initialized) {
        return false;
    }

    float sum_x = 0, sum_y = 0, sum_z = 0;

    for (int i = 0; i < MPU6050_CALIB_SAMPLES; i++) {
        if (_mpu6050_read()) {
            sum_x += mpu6050_state.accel_x;
            sum_y += mpu6050_state.accel_y;
            sum_z += mpu6050_state.accel_z;
        }
    }

    mpu6050_state.calib_x = sum_x / MPU6050_CALIB_SAMPLES;
    mpu6050_state.calib_y = sum_y / MPU6050_CALIB_SAMPLES;
    mpu6050_state.calib_z = sum_z / MPU6050_CALIB_SAMPLES;
    mpu6050_state.calibrated = true;

    return true;
}

uint16_t SensorManager_GetHealthStatus(void)
{
    _update_health_status();
    return sensor_health_flags;
}

void SensorManager_ResetErrorCounters(void)
{
    dht22_state.error_count = 0;
    mpu6050_state.error_count = 0;
}

bool SensorManager_IsReady(void)
{
    return (dht22_state.initialized && mpu6050_state.initialized);
}

static bool _dht22_init(void)
{
    dht22_state.temperature = 25.0f;
    dht22_state.humidity = 50.0f;
    dht22_state.error_count = 0;
    dht22_state.initialized = true;
    return true;
}

static bool _dht22_read(void)
{
    if (!dht22_state.initialized) {
        return false;
    }

    static float temp_variation = 0.1f;
    static float humid_variation = 0.2f;

    dht22_state.temperature += temp_variation;
    dht22_state.humidity += humid_variation;

    if (dht22_state.temperature > 35.0f) temp_variation = -0.1f;
    if (dht22_state.temperature < 20.0f) temp_variation = 0.1f;
    if (dht22_state.humidity > 70.0f) humid_variation = -0.2f;
    if (dht22_state.humidity < 40.0f) humid_variation = 0.2f;

    dht22_state.last_read_time = 0;

    return true;
}

static bool _mpu6050_init(void)
{
    mpu6050_state.accel_x = 0.0f;
    mpu6050_state.accel_y = 0.0f;
    mpu6050_state.accel_z = 9.81f;
    mpu6050_state.calib_x = 0.0f;
    mpu6050_state.calib_y = 0.0f;
    mpu6050_state.calib_z = 9.81f;
    mpu6050_state.error_count = 0;
    mpu6050_state.initialized = true;
    mpu6050_state.calibrated = false;
    return true;
}

static bool _mpu6050_read(void)
{
    if (!mpu6050_state.initialized) {
        return false;
    }

    static float vib_x = 0.0f, vib_y = 0.0f;
    float vibration_freq = 0.05f;

    vib_x = 0.5f * sinf(vib_x * 3.14159f * vibration_freq);
    vib_y = 0.3f * cosf(vib_y * 3.14159f * vibration_freq);

    mpu6050_state.accel_x = vib_x;
    mpu6050_state.accel_y = vib_y;
    mpu6050_state.accel_z = 9.81f;

    return true;
}

static bool _mpu6050_write_register(uint8_t reg, uint8_t value)
{
    (void)reg;
    (void)value;
    return true;
}


static uint8_t _mpu6050_read_register(uint8_t reg)
{
    (void)reg;
    return 0x68;
}

static void _update_health_status(void)
{
    if (dht22_state.error_count > DHT22_ERROR_THRESHOLD) {
        sensor_health_flags &= ~SENSOR_HEALTH_DHT22_OK;
    } else if (dht22_state.initialized) {
        sensor_health_flags |= SENSOR_HEALTH_DHT22_OK;
    }

    if (mpu6050_state.error_count > DHT22_ERROR_THRESHOLD) {
        sensor_health_flags &= ~SENSOR_HEALTH_MPU6050_OK;
    } else if (mpu6050_state.initialized) {
        sensor_health_flags |= SENSOR_HEALTH_MPU6050_OK;
    }
}
