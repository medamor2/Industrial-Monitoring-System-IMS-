#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "config.h"
#include "sensor_manager.h"
#include "anomaly_detection.h"
#include "communication.h"

#if ACTIVE_PLATFORM == PLATFORM_ESP32
    #include "freertos/FreeRTOS.h"
    #include "freertos/task.h"
    #include "freertos/queue.h"
    #include "freertos/semphr.h"
#endif


typedef struct {
    SensorDataPacket data;
    uint32_t timestamp;
} SensorQueueItem;

static QueueHandle_t sensor_queue = NULL;
static QueueHandle_t alert_queue = NULL;
static SemaphoreHandle_t system_mutex = NULL;


typedef struct {
    uint32_t uptime_seconds;
    uint32_t sensor_reads_total;
    uint32_t anomalies_detected;
    uint32_t alerts_sent;
    uint8_t system_health;
    bool sensor_task_running;
    bool anomaly_task_running;
    bool communication_task_running;
} SystemState;

static SystemState system_state = {0};

static void vWiFiTask(void *pvParameters);
static void vSensorTask(void *pvParameters);
static void vAnomalyDetectionTask(void *pvParameters);
static void vCommunicationTask(void *pvParameters);


static void _init_logging(void)
{
    #if ENABLE_SERIAL_DEBUG
    printf("\n=====================================\n");
    printf("Industrial Monitoring System v1.0\n");
    printf("Author: Mohamed Moncef Amor\n");
    printf("Platform: ESP32\n");
    printf("=====================================\n\n");
    #endif
}

static void _log(const char *level, const char *message)
{
    #if ENABLE_SERIAL_DEBUG
    printf("[%s] %s\n", level, message);
    #endif
}

static uint32_t _get_timestamp(void)
{
    static uint32_t fake_time = 0;
    return fake_time++;
}

static void _update_system_health(void)
{
    uint8_t health = 0;

    if (SensorManager_GetHealthStatus() & SENSOR_HEALTH_DHT22_OK) {
        health |= (1 << 0);
    }
    if (SensorManager_GetHealthStatus() & SENSOR_HEALTH_MPU6050_OK) {
        health |= (1 << 1);
    }
    if (Communication_GetStatus() == COMM_STATUS_MQTT_CONNECTED) {
        health |= (1 << 2);
    }

    xSemaphoreTake(system_mutex, portMAX_DELAY);
    system_state.system_health = health;
    xSemaphoreGive(system_mutex);
}

static void vWiFiTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(5000);

    _log("INFO", "WiFi Task started");

    xSemaphoreTake(system_mutex, portMAX_DELAY);
    system_state.sensor_task_running = true;
    xSemaphoreGive(system_mutex);

    while (1) {
        if (!Communication_IsMQTTConnected()) {
            _log("WARNING", "MQTT disconnected - attempting reconnection");
            Communication_HandleKeepAlive();
        } else {
            Communication_HandleKeepAlive();
        }

        _update_system_health();

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

static void vSensorTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(SENSOR_SAMPLING_RATE_MS);

    _log("INFO", "Sensor Task started");

    if (!SensorManager_Init()) {
        _log("ERROR", "Sensor initialization failed!");
        vTaskDelete(NULL);
        return;
    }

    _log("INFO", "Calibrating accelerometer...");
    if (SensorManager_CalibrateMPU6050()) {
        _log("INFO", "Accelerometer calibration complete");
    }

    xSemaphoreTake(system_mutex, portMAX_DELAY);
    system_state.sensor_task_running = true;
    xSemaphoreGive(system_mutex);

    while (1) {
        float temperature = 0, humidity = 0;
        float accel_x = 0, accel_y = 0, accel_z = 0;

        bool temp_ok = SensorManager_ReadDHT22(&temperature, &humidity);
        bool accel_ok = SensorManager_ReadMPU6050(&accel_x, &accel_y, &accel_z);

        if (temp_ok && accel_ok) {
            SensorDataPacket packet = {
                .timestamp = _get_timestamp(),
                .temperature = temperature,
                .humidity = humidity,
                .accel_x = accel_x,
                .accel_y = accel_y,
                .accel_z = accel_z,
                .vibration_magnitude = SensorManager_CalculateVibrationMagnitude(accel_x, accel_y, accel_z),
                .sensor_health = SensorManager_GetHealthStatus(),
                .anomaly_flags = 0
            };

            if (xQueueSend(sensor_queue, &packet, pdMS_TO_TICKS(100)) == pdPASS) {
                xSemaphoreTake(system_mutex, portMAX_DELAY);
                system_state.sensor_reads_total++;
                xSemaphoreGive(system_mutex);

                #if ENABLE_SERIAL_DEBUG && ACTIVE_LOG_LEVEL <= LOG_LEVEL_DEBUG
                printf("[SENSOR] T=%.1f°C H=%.0f%% Vib=%.2fm/s²\n", 
                       temperature, humidity, packet.vibration_magnitude);
                #endif
            }
        } else {
            _log("WARNING", "Sensor read failed - retrying");
        }

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

static void vAnomalyDetectionTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(ANOMALY_CHECK_INTERVAL_MS);

    _log("INFO", "Anomaly Detection Task started");

    if (!AnomalyDetection_Init()) {
        _log("ERROR", "Anomaly detection initialization failed!");
        vTaskDelete(NULL);
        return;
    }

    xSemaphoreTake(system_mutex, portMAX_DELAY);
    system_state.anomaly_task_running = true;
    xSemaphoreGive(system_mutex);

    while (1) {
        SensorDataPacket data;

        if (xQueueReceive(sensor_queue, &data, pdMS_TO_TICKS(2000)) == pdPASS) {
            uint8_t anomalies = 0;
            AnomalyAlert alert = {0};

            int anomaly_count = AnomalyDetection_Analyze(&data, &anomalies, &alert);

            if (anomaly_count > 0) {
                data.anomaly_flags = anomalies;

                #if ENABLE_SERIAL_DEBUG && ACTIVE_LOG_LEVEL <= LOG_LEVEL_WARNING
                printf("[ANOMALY] %s detected: %.2f (threshold: %.2f)\n",
                       alert.description, alert.sensor_value, alert.threshold_value);
                #endif

                if (xQueueSend(alert_queue, &alert, pdMS_TO_TICKS(100)) == pdPASS) {
                    xSemaphoreTake(system_mutex, portMAX_DELAY);
                    system_state.anomalies_detected++;
                    xSemaphoreGive(system_mutex);
                }
            }

            float mean = AnomalyDetection_GetTrendMean();
            float stddev = AnomalyDetection_GetTrendStdDev();

            #if ENABLE_SERIAL_DEBUG && ACTIVE_LOG_LEVEL <= LOG_LEVEL_DEBUG
            printf("[TREND] Mean=%.2f StdDev=%.2f\n", mean, stddev);
            #endif
        }

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

static void vCommunicationTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(TELEMETRY_SEND_INTERVAL_MS);

    _log("INFO", "Communication Task started");

    if (!Communication_Init()) {
        _log("ERROR", "Communication initialization failed!");
        vTaskDelete(NULL);
        return;
    }

    xSemaphoreTake(system_mutex, portMAX_DELAY);
    system_state.communication_task_running = true;
    xSemaphoreGive(system_mutex);

    Communication_PublishStatus(true);

    uint32_t heartbeat_counter = 0;

    while (1) {
        AnomalyAlert alert;
        if (xQueueReceive(alert_queue, &alert, 0) == pdPASS) {
            if (Communication_SendAlert(&alert)) {
                xSemaphoreTake(system_mutex, portMAX_DELAY);
                system_state.alerts_sent++;
                xSemaphoreGive(system_mutex);
            }
        }

        if (heartbeat_counter++ >= 6) {
            Communication_PublishStatus(true);
            heartbeat_counter = 0;

            #if ENABLE_SERIAL_DEBUG && ACTIVE_LOG_LEVEL <= LOG_LEVEL_INFO
            printf("[STATS] Reads: %u | Anomalies: %u | Alerts: %u | Health: 0x%02x\n",
                   system_state.sensor_reads_total,
                   system_state.anomalies_detected,
                   system_state.alerts_sent,
                   system_state.system_health);
            #endif
        }

        Communication_HandleKeepAlive();

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

void app_main(void)
{
    _init_logging();

    system_mutex = xSemaphoreCreateMutex();
    if (system_mutex == NULL) {
        _log("ERROR", "Failed to create mutex");
        return;
    }

    sensor_queue = xQueueCreate(SENSOR_DATA_BUFFER_SIZE, sizeof(SensorDataPacket));
    alert_queue = xQueueCreate(ALERT_QUEUE_SIZE, sizeof(AnomalyAlert));

    if (sensor_queue == NULL || alert_queue == NULL) {
        _log("ERROR", "Failed to create queues");
        return;
    }

    _log("INFO", "System initialization complete");

    BaseType_t task_created;

    task_created = xTaskCreatePinnedToCore(
        vWiFiTask,
        "WiFi_Task",
        TASK_STACK_WIFI,
        NULL,
        TASK_PRIORITY_WIFI,
        NULL,
        1
    );
    if (task_created != pdPASS) {
        _log("ERROR", "Failed to create WiFi task");
    }

    task_created = xTaskCreatePinnedToCore(
        vSensorTask,
        "Sensor_Task",
        TASK_STACK_SENSOR,
        NULL,
        TASK_PRIORITY_SENSOR,
        NULL,
        0
    );
    if (task_created != pdPASS) {
        _log("ERROR", "Failed to create Sensor task");
    }

    task_created = xTaskCreatePinnedToCore(
        vAnomalyDetectionTask,
        "Anomaly_Task",
        TASK_STACK_ANOMALY,
        NULL,
        TASK_PRIORITY_ANOMALY,
        NULL,
        0
    );
    if (task_created != pdPASS) {
        _log("ERROR", "Failed to create Anomaly Detection task");
    }

    task_created = xTaskCreatePinnedToCore(
        vCommunicationTask,
        "Comms_Task",
        TASK_STACK_COMMS,
        NULL,
        TASK_PRIORITY_COMMS,
        NULL,
        1
    );
    if (task_created != pdPASS) {
        _log("ERROR", "Failed to create Communication task");
    }

    _log("INFO", "All tasks created - scheduler running");
}
