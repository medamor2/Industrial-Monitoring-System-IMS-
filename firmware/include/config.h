/**
 * @file config.h
 * @brief Global configuration for Industrial Monitoring System
 * @author Mohamed Moncef Amor
 * @date 2026
 *
 * This header contains all system configuration parameters including:
 * - Hardware pin assignments
 * - Task priorities and stack sizes
 * - Sensor thresholds
 * - Communication parameters
 * - Anomaly detection settings
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <cstdint>

// ============================================================================
// PLATFORM SELECTION
// ============================================================================
#define PLATFORM_ESP32  1
#define PLATFORM_STM32  2
#define ACTIVE_PLATFORM PLATFORM_ESP32

// ============================================================================
// HARDWARE PIN CONFIGURATION (ESP32)
// ============================================================================
// DHT22 Temperature Sensor
#define DHT22_PIN               19          // GPIO pin for DHT22 data
#define DHT22_POWER_PIN         23          // GPIO pin for DHT22 power control

// MPU6050 Vibration Sensor (I2C)
#define MPU6050_SDA_PIN         21          // I2C SDA pin
#define MPU6050_SCL_PIN         22          // I2C SCL pin
#define MPU6050_ADDRESS         0x68        // Default I2C address

// MQTT & WiFi
#define WIFI_SSID               "YOUR_SSID"
#define WIFI_PASSWORD           "YOUR_PASSWORD"
#define MQTT_BROKER_IP          "192.168.1.100"
#define MQTT_BROKER_PORT        1883

// ============================================================================
// FREERTOS TASK CONFIGURATION
// ============================================================================
// Task priorities (0-24, higher number = higher priority)
#define TASK_PRIORITY_WIFI      (tskIDLE_PRIORITY + 3)
#define TASK_PRIORITY_SENSOR    (tskIDLE_PRIORITY + 2)
#define TASK_PRIORITY_ANOMALY   (tskIDLE_PRIORITY + 2)
#define TASK_PRIORITY_COMMS     (tskIDLE_PRIORITY + 1)

// Task stack sizes (in words for ESP32, multiply by 4 for bytes)
#define TASK_STACK_WIFI         4096        // WiFi task stack
#define TASK_STACK_SENSOR       2048        // Sensor reading task stack
#define TASK_STACK_ANOMALY      2048        // Anomaly detection task stack
#define TASK_STACK_COMMS        3072        // Communication task stack

// Task cycle times (in milliseconds)
#define SENSOR_SAMPLING_RATE_MS 500         // Read sensors every 500ms
#define ANOMALY_CHECK_INTERVAL_MS 1000      // Check for anomalies every 1000ms
#define TELEMETRY_SEND_INTERVAL_MS 5000    // Send telemetry every 5 seconds
#define MQTT_KEEP_ALIVE_S       60          // MQTT keep-alive in seconds

// ============================================================================
// SENSOR CONFIGURATION
// ============================================================================
// DHT22 Temperature Sensor
#define DHT22_READ_TIMEOUT_MS   1000        // Max time to wait for DHT22 reading
#define DHT22_ERROR_THRESHOLD   3           // Consecutive errors before flagging

// MPU6050 Vibration Sensor
#define MPU6050_SAMPLE_RATE     100         // Hz
#define MPU6050_SCALE_FACTOR    16384.0f    // For ±2g range
#define MPU6050_CALIB_SAMPLES   100         // Calibration sample count

// ============================================================================
// ANOMALY DETECTION THRESHOLDS
// ============================================================================
// Temperature thresholds (Celsius)
#define TEMP_WARNING_HIGH       45.0f       // Warning threshold (high)
#define TEMP_ALERT_HIGH         50.0f       // Critical alert threshold (high)
#define TEMP_WARNING_LOW        5.0f        // Warning threshold (low)
#define TEMP_ALERT_LOW          0.0f        // Critical alert threshold (low)

// Humidity thresholds (%)
#define HUMIDITY_WARNING_HIGH   80.0f       // Warning threshold (high)
#define HUMIDITY_ALERT_HIGH     90.0f       // Critical alert threshold (high)
#define HUMIDITY_WARNING_LOW    30.0f       // Warning threshold (low)
#define HUMIDITY_ALERT_LOW      20.0f       // Critical alert threshold (low)

// Vibration thresholds (acceleration in m/s²)
#define VIBRATION_WARNING       2.5f        // Warning threshold
#define VIBRATION_ALERT         4.5f        // Critical alert threshold
#define VIBRATION_MOVING_THRESHOLD 0.1f     // Min acceleration to detect motion

// ============================================================================
// DATA BUFFER CONFIGURATION
// ============================================================================
#define SENSOR_DATA_BUFFER_SIZE 100         // Circular buffer size for sensor data
#define ALERT_QUEUE_SIZE        32          // Queue size for alert messages
#define TELEMETRY_QUEUE_SIZE    16          // Queue size for telemetry packets

// ============================================================================
// MQTT TOPICS
// ============================================================================
#define MQTT_BASE_TOPIC         "factory/machine/unit01"
#define MQTT_TELEMETRY_TOPIC    MQTT_BASE_TOPIC "/telemetry"
#define MQTT_ALERT_TOPIC        MQTT_BASE_TOPIC "/alerts"
#define MQTT_STATUS_TOPIC       MQTT_BASE_TOPIC "/status"
#define MQTT_CONFIG_TOPIC       MQTT_BASE_TOPIC "/config"

// ============================================================================
// LOGGING & DEBUG
// ============================================================================
#define ENABLE_SERIAL_DEBUG     1
#define SERIAL_BAUD_RATE        115200
#define LOG_LEVEL_DEBUG         0
#define LOG_LEVEL_INFO          1
#define LOG_LEVEL_WARNING       2
#define LOG_LEVEL_ERROR         3
#define ACTIVE_LOG_LEVEL        LOG_LEVEL_INFO

// ============================================================================
// SYSTEM LIMITS & SAFETY
// ============================================================================
#define MAX_CONSECUTIVE_ERRORS  5
#define WATCHDOG_TIMEOUT_S      30          // Watchdog timer in seconds
#define SENSOR_ERROR_RECOVERY_MS 2000       // Time before retry on error
#define MAX_MQTT_RECONNECT_ATTEMPTS 10

// ============================================================================
// DATA STRUCTURES - Telemetry Payload
// ============================================================================
typedef struct {
    uint32_t timestamp;                     // Unix timestamp
    float temperature;                      // Temperature in °C
    float humidity;                         // Humidity in %
    float accel_x, accel_y, accel_z;       // Acceleration in m/s²
    float vibration_magnitude;              // Combined vibration magnitude
    uint16_t sensor_health;                 // Bit flags for sensor status
    uint8_t anomaly_flags;                  // Bit flags for anomalies detected
} SensorDataPacket;

// ============================================================================
// ANOMALY FLAGS
// ============================================================================
#define ANOMALY_TEMP_HIGH               (1 << 0)
#define ANOMALY_TEMP_LOW                (1 << 1)
#define ANOMALY_HUMIDITY_HIGH           (1 << 2)
#define ANOMALY_HUMIDITY_LOW            (1 << 3)
#define ANOMALY_VIBRATION_HIGH          (1 << 4)
#define ANOMALY_SENSOR_DHT_ERROR        (1 << 5)
#define ANOMALY_SENSOR_MPU_ERROR        (1 << 6)

// ============================================================================
// SENSOR HEALTH FLAGS
// ============================================================================
#define SENSOR_HEALTH_DHT22_OK          (1 << 0)
#define SENSOR_HEALTH_MPU6050_OK        (1 << 1)
#define SENSOR_HEALTH_WIFI_CONNECTED    (1 << 2)
#define SENSOR_HEALTH_MQTT_CONNECTED    (1 << 3)

#endif // CONFIG_H
