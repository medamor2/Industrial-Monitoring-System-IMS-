#include "anomaly_detection.h"
#include "config.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    float warning_high;
    float alert_high;
    float warning_low;
    float alert_low;
    bool in_warning;
    bool in_alert;
} ThresholdState;

typedef struct {
    float samples[SENSOR_DATA_BUFFER_SIZE];
    uint16_t head;
    uint16_t count;
    float sum;
    float sum_sq;
} TrendBuffer;

static ThresholdState temp_thresholds = {
    .warning_high = TEMP_WARNING_HIGH,
    .alert_high = TEMP_ALERT_HIGH,
    .warning_low = TEMP_WARNING_LOW,
    .alert_low = TEMP_ALERT_LOW,
    .in_warning = false,
    .in_alert = false
};

static ThresholdState humidity_thresholds = {
    .warning_high = HUMIDITY_WARNING_HIGH,
    .alert_high = HUMIDITY_ALERT_HIGH,
    .warning_low = HUMIDITY_WARNING_LOW,
    .alert_low = HUMIDITY_ALERT_LOW,
    .in_warning = false,
    .in_alert = false
};

static float vibration_warning = VIBRATION_WARNING;
static float vibration_alert = VIBRATION_ALERT;
static bool vibration_in_warning = false;
static bool vibration_in_alert = false;

static TrendBuffer trend_buffer = {
    .head = 0,
    .count = 0,
    .sum = 0.0f,
    .sum_sq = 0.0f
};

static bool module_initialized = false;

static bool _check_threshold_with_hysteresis(
    float value,
    ThresholdState *state,
    uint8_t *anomaly_flags,
    uint8_t warning_flag,
    uint8_t alert_flag
);

static void _add_to_trend_buffer(float value);
static void _update_trend_statistics(void);
static const char *_get_anomaly_description(uint8_t anomaly_flag);

bool AnomalyDetection_Init(void)
{
    memset(&trend_buffer, 0, sizeof(TrendBuffer));
    module_initialized = true;
    return true;
}

int AnomalyDetection_Analyze(const SensorDataPacket *data, uint8_t *anomalies, AnomalyAlert *alert)
{
    if (!data || !anomalies) {
        return 0;
    }

    if (!module_initialized) {
        return 0;
    }

    *anomalies = 0;
    int anomaly_count = 0;

    _add_to_trend_buffer(data->temperature);

    uint8_t temp_flags = 0;
    if (AnomalyDetection_CheckTemperature(data->temperature, &temp_flags)) {
        *anomalies |= temp_flags;
        anomaly_count++;

        if (alert && (temp_flags & ANOMALY_TEMP_HIGH)) {
            alert->timestamp = data->timestamp;
            alert->anomaly_type = ANOMALY_TEMP_HIGH;
            alert->sensor_value = data->temperature;
            alert->threshold_value = temp_thresholds.alert_high;
            alert->description = "Temperature too high - possible overheating";
        }
        if (alert && (temp_flags & ANOMALY_TEMP_LOW)) {
            alert->timestamp = data->timestamp;
            alert->anomaly_type = ANOMALY_TEMP_LOW;
            alert->sensor_value = data->temperature;
            alert->threshold_value = temp_thresholds.alert_low;
            alert->description = "Temperature too low - possible cooling failure";
        }
    }

    uint8_t humidity_flags = 0;
    if (AnomalyDetection_CheckHumidity(data->humidity, &humidity_flags)) {
        *anomalies |= humidity_flags;
        anomaly_count++;

        if (alert && (humidity_flags & ANOMALY_HUMIDITY_HIGH)) {
            alert->timestamp = data->timestamp;
            alert->anomaly_type = ANOMALY_HUMIDITY_HIGH;
            alert->sensor_value = data->humidity;
            alert->threshold_value = humidity_thresholds.alert_high;
            alert->description = "Humidity too high - condensation risk";
        }
        if (alert && (humidity_flags & ANOMALY_HUMIDITY_LOW)) {
            alert->timestamp = data->timestamp;
            alert->anomaly_type = ANOMALY_HUMIDITY_LOW;
            alert->sensor_value = data->humidity;
            alert->threshold_value = humidity_thresholds.alert_low;
            alert->description = "Humidity too low - electrostatic risk";
        }
    }

    uint8_t vibration_flags = 0;
    if (AnomalyDetection_CheckVibration(data->vibration_magnitude, &vibration_flags)) {
        *anomalies |= vibration_flags;
        anomaly_count++;

        if (alert && (vibration_flags & ANOMALY_VIBRATION_HIGH)) {
            alert->timestamp = data->timestamp;
            alert->anomaly_type = ANOMALY_VIBRATION_HIGH;
            alert->sensor_value = data->vibration_magnitude;
            alert->threshold_value = vibration_alert;
            alert->description = "Excessive vibration - possible bearing failure";
        }
    }

    return anomaly_count;
}

bool AnomalyDetection_CheckTemperature(float temperature, uint8_t *anomaly_flags)
{
    if (!anomaly_flags) {
        return false;
    }

    *anomaly_flags = 0;

    return _check_threshold_with_hysteresis(
        temperature,
        &temp_thresholds,
        anomaly_flags,
        ANOMALY_TEMP_HIGH,
        ANOMALY_TEMP_LOW
    );
}

bool AnomalyDetection_CheckHumidity(float humidity, uint8_t *anomaly_flags)
{
    if (!anomaly_flags) {
        return false;
    }

    *anomaly_flags = 0;

    return _check_threshold_with_hysteresis(
        humidity,
        &humidity_thresholds,
        anomaly_flags,
        ANOMALY_HUMIDITY_HIGH,
        ANOMALY_HUMIDITY_LOW
    );
}

bool AnomalyDetection_CheckVibration(float vibration_magnitude, uint8_t *anomaly_flags)
{
    if (!anomaly_flags) {
        return false;
    }

    *anomaly_flags = 0;
    bool anomaly_detected = false;

    if (vibration_magnitude >= vibration_alert) {
        if (!vibration_in_alert) {
            vibration_in_alert = true;
            vibration_in_warning = true;
            *anomaly_flags |= ANOMALY_VIBRATION_HIGH;
            anomaly_detected = true;
        }
    } else if (vibration_magnitude < (vibration_alert * 0.9f)) {
        vibration_in_alert = false;
        vibration_in_warning = false;
    }

    return anomaly_detected;
}

bool AnomalyDetection_SetThreshold(uint8_t param_id, float value)
{
    if (value <= 0) {
        return false;
    }

    switch (param_id) {
        case 0:
            temp_thresholds.warning_high = value;
            break;
        case 1:
            temp_thresholds.alert_high = value;
            break;
        case 2:
            vibration_alert = value;
            break;
        default:
            return false;
    }

    return true;
}

float AnomalyDetection_GetThreshold(uint8_t param_id)
{
    switch (param_id) {
        case 0:
            return temp_thresholds.warning_high;
        case 1:
            return temp_thresholds.alert_high;
        case 2:
            return vibration_alert;
        default:
            return 0.0f;
    }
}

float AnomalyDetection_GetTrendMean(void)
{
    if (trend_buffer.count == 0) {
        return 0.0f;
    }
    return trend_buffer.sum / trend_buffer.count;
}

float AnomalyDetection_GetTrendStdDev(void)
{
    if (trend_buffer.count < 2) {
        return 0.0f;
    }

    float mean = trend_buffer.sum / trend_buffer.count;
    float variance = (trend_buffer.sum_sq / trend_buffer.count) - (mean * mean);

    if (variance < 0) {
        variance = 0;
    }

    return sqrtf(variance);
}

void AnomalyDetection_Reset(void)
{
    memset(&trend_buffer, 0, sizeof(TrendBuffer));
    temp_thresholds.in_warning = false;
    temp_thresholds.in_alert = false;
    humidity_thresholds.in_warning = false;
    humidity_thresholds.in_alert = false;
    vibration_in_warning = false;
    vibration_in_alert = false;
}

static bool _check_threshold_with_hysteresis(
    float value,
    ThresholdState *state,
    uint8_t *anomaly_flags,
    uint8_t warning_flag,
    uint8_t alert_flag
)
{
    if (!state || !anomaly_flags) {
        return false;
    }

    bool anomaly = false;

    if (value >= state->alert_high) {
        if (!state->in_alert) {
            state->in_alert = true;
            state->in_warning = true;
            *anomaly_flags |= warning_flag;
            anomaly = true;
        }
    } else if (value < (state->alert_high * 0.9f)) {
        state->in_alert = false;
        state->in_warning = false;
    } else if (value >= state->warning_high && !state->in_warning) {
        state->in_warning = true;
        *anomaly_flags |= warning_flag;
        anomaly = true;
    } else if (value < (state->warning_high * 0.95f)) {
        state->in_warning = false;
    }

    if (value <= state->alert_low) {
        if (!state->in_alert) {
            state->in_alert = true;
            state->in_warning = true;
            *anomaly_flags |= alert_flag;
            anomaly = true;
        }
    } else if (value > (state->alert_low * 1.1f)) {
        state->in_alert = false;
        state->in_warning = false;
    } else if (value <= state->warning_low && !state->in_warning) {
        state->in_warning = true;
        *anomaly_flags |= alert_flag;
        anomaly = true;
    } else if (value > (state->warning_low * 1.05f)) {
        state->in_warning = false;
    }

    return anomaly;
}

static void _add_to_trend_buffer(float value)
{
    if (trend_buffer.count >= SENSOR_DATA_BUFFER_SIZE) {
        trend_buffer.sum -= trend_buffer.samples[trend_buffer.head];
        trend_buffer.sum_sq -= (trend_buffer.samples[trend_buffer.head] * trend_buffer.samples[trend_buffer.head]);
    } else {
        trend_buffer.count++;
    }

    trend_buffer.samples[trend_buffer.head] = value;
    trend_buffer.sum += value;
    trend_buffer.sum_sq += (value * value);

    trend_buffer.head = (trend_buffer.head + 1) % SENSOR_DATA_BUFFER_SIZE;
}
static const char *_get_anomaly_description(uint8_t anomaly_flag)
{
    switch (anomaly_flag) {
        case ANOMALY_TEMP_HIGH:
            return "Temperature High Alert";
        case ANOMALY_TEMP_LOW:
            return "Temperature Low Alert";
        case ANOMALY_HUMIDITY_HIGH:
            return "Humidity High Alert";
        case ANOMALY_HUMIDITY_LOW:
            return "Humidity Low Alert";
        case ANOMALY_VIBRATION_HIGH:
            return "Vibration High Alert";
        case ANOMALY_SENSOR_DHT_ERROR:
            return "DHT22 Sensor Error";
        case ANOMALY_SENSOR_MPU_ERROR:
            return "MPU6050 Sensor Error";
        default:
            return "Unknown Anomaly";
    }
}
