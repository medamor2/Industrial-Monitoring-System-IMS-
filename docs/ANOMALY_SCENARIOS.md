# Anomaly Detection Scenarios

This document describes real-world anomaly scenarios that the Industrial Monitoring System can detect and handle.

## Scenario 1: Bearing Temperature Overheat

### Timeline
```
T+0min:   Machine starts normally - Temp: 25°C, Vibration: 0.4 m/s²
T+5min:   Temperature rises - Temp: 35°C, Vibration: 0.5 m/s² (normal op)
T+10min:  Temperature increasing - Temp: 40°C, Vibration: 0.6 m/s²
T+15min:  WARNING - Temp: 46°C, Vibration: 1.2 m/s² (slight increase)
T+18min:  ALERT TRIGGERED - Temp: 51°C (exceeds 50°C threshold)
T+19min:  Vibration spike: 1.8 m/s² - Confirms bearing wear
```

### Detection Process
1. **Temperature Check** (Anomaly Task)
   - Sensor reads 51°C
   - Compared against TEMP_ALERT_HIGH = 50°C
   - Exceeds threshold → ANOMALY_TEMP_HIGH flag set
   - Hysteresis prevents alert jitter

2. **Anomaly Alert Generated**
   - Type: Temperature High Alert
   - Sensor value: 51°C
   - Threshold: 50°C
   - Description: "Temperature too high - possible overheating"

3. **Communication & Action**
   - Alert queued for MQTT transmission
   - Published to: `factory/machine/unit01/alerts`
   - Payload:
   ```json
   {
     "timestamp": 1234567890,
     "type": 0x01,
     "value": 51.2,
     "threshold": 50.0,
     "severity": "CRITICAL"
   }
   ```

4. **Operator Response**
   - Alert received at monitoring station
   - Investigation: Check lubrication, cooling system
   - Action: Reduce load or shut down for maintenance

### Prevention
- Temperature trending shows gradual rise
- Predictive model could trigger maintenance alert before failure
- Standard deviation increase indicates developing issue

---

## Scenario 2: Sudden Vibration Spike (Bearing Failure)

### Event
```
T+0sec:   Normal operation - Vibration: 0.45 m/s²
T+1sec:   Sudden spike - Vibration: 5.8 m/s² (Imbalance detected!)
T+2sec:   Vibration drops - Vibration: 5.1 m/s² (System compensating)
T+3sec:   Back to spike - Vibration: 5.5 m/s²
```

### Technical Details
```cpp
// Vector calculation from MPU6050
accel_x = 2.1 m/s²
accel_y = 3.2 m/s²
accel_z = 9.81 m/s² (gravity)

vibration_magnitude = sqrt(2.1² + 3.2² + (9.81-9.81)²)
                    = sqrt(4.41 + 10.24)
                    = sqrt(14.65)
                    ≈ 3.83 m/s² (but we also get bearing frequency component)
```

### Detection and Response
1. **Immediate Detection** (< 10ms)
   - AnomalyDetection_CheckVibration() called
   - Magnitude: 5.8 m/s² > threshold: 4.5 m/s²
   - Flag set: ANOMALY_VIBRATION_HIGH

2. **Alert Details**
   ```cpp
   AnomalyAlert {
       timestamp: 1234567891,
       anomaly_type: ANOMALY_VIBRATION_HIGH,
       sensor_value: 5.8,
       threshold_value: 4.5,
       description: "Excessive vibration - possible bearing failure"
   }
   ```

3. **System Action**
   - Alert transmitted immediately (high priority)
   - Telemetry updated with anomaly flags
   - Status published: System degraded

4. **Expected Outcome**
   - Machine shutdown or load reduction
   - Physical inspection confirms bearing wear
   - Replacement scheduled before catastrophic failure

---

## Scenario 3: Environmental Humidity Drift

### Gradual Increase Over Time
```
Hour 0:  RH 45% - Normal industrial environment
Hour 1:  RH 52%
Hour 2:  RH 60% - WARNING: Humidity increasing
Hour 3:  RH 72%
Hour 4:  RH 81% - WARNING threshold (80°C)
Hour 5:  RH 89% - Below ALERT threshold (90%)
Hour 6:  RH 92% - ALERT: Humidity too high!
```

### Root Cause Analysis
- Ventilation system degradation
- Roof leak or water intrusion
- Cooling system not dehumidifying

### Detection Sequence

1. **First Warning** (at 81%)
   ```cpp
   humidity_thresholds.in_warning = true;
   *anomaly_flags |= ANOMALY_HUMIDITY_HIGH;
   ```
   - Alert sent but not critical
   - Suggests checking environmental conditions

2. **Critical Alert** (at 92%)
   - ANOMALY_HUMIDITY_HIGH flag confirmed
   - Risk: Condensation on electronics
   - Risk: Mold growth
   - Risk: Component corrosion

3. **Trending Information**
   ```cpp
   Mean humidity: 65.3%
   Std Dev: 12.1%
   Trend: Rising (slope = 1.2%/hour)
   ```
   - Predictive: Will exceed safe limits in 8 hours
   - Trigger: Preventative action now

4. **System Response**
   - Continuous monitoring
   - Alert sent every telemetry cycle (5 seconds)
   - If trend continues, escalate to critical maintenance

---

## Scenario 4: Sensor Failure (DHT22 Error)

### Timeline
```
Cycle 1:  DHT22 read OK - Temp: 28.5°C, Humidity: 55%
Cycle 2:  DHT22 read timeout - Retry
Cycle 3:  DHT22 read timeout - Retry (error_count = 2)
Cycle 4:  DHT22 read timeout - Retry (error_count = 3, threshold!)
Cycle 5:  DHT22 read timeout - error_count = 4
```

### Detection Mechanism
```cpp
// In sensor_manager.cpp
if (!_dht22_read()) {
    dht22_state.error_count++;
    if (dht22_state.error_count > DHT22_ERROR_THRESHOLD) {  // 3
        sensor_health_flags &= ~SENSOR_HEALTH_DHT22_OK;
        // Mark DHT22 as failed
    }
    return false;
}
```

### Anomaly Classification
- Flag: ANOMALY_SENSOR_DHT_ERROR (bit 5)
- Severity: CRITICAL
- Impact: Temperature/humidity monitoring unavailable

### Alert Structure
```json
{
  "timestamp": 1234567892,
  "type": 0x20,
  "value": 0.0,
  "threshold": 3.0,
  "severity": "CRITICAL",
  "description": "DHT22 Sensor Error - Replace or check connection"
}
```

### Investigation Steps
1. Check DHT22 GPIO connection (GPIO 19)
2. Verify I2C bus voltage levels
3. Check DHT22 power supply (GPIO 23)
4. Replace sensor if defective

### Fallback Behavior
- System continues with other sensors
- Humidity warnings disabled
- Temperature-only monitoring active
- Operator alerted to sensor failure

---

## Scenario 5: Combined Multi-Parameter Anomaly

### Complex Failure: Cooling System Degradation

```
Timeline Correlation:
├─ Hour 1:  Temperature: 28°C, Humidity: 55%, Vibration: 0.4 m/s²
├─ Hour 2:  Temperature: 32°C, Humidity: 62%, Vibration: 0.5 m/s²
├─ Hour 3:  Temperature: 38°C, Humidity: 70%, Vibration: 0.7 m/s²
├─ Hour 4:  Temperature: 44°C, Humidity: 78%, Vibration: 1.2 m/s²
├─ Hour 5:  Temperature: 48°C, Humidity: 85%, Vibration: 2.1 m/s²
├─ Hour 6:  Temperature: 52°C ⚠️ TEMP_ALERT
├─       :  Humidity: 91% ⚠️ HUMIDITY_ALERT
├─       :  Vibration: 4.8 m/s² ⚠️ VIBRATION_ALERT
└─ Hour 7:  ALL THREE PARAMETERS CRITICAL
```

### Statistical Analysis
```cpp
// Trend statistics
Temperature mean:  41.2°C
Temperature std:   8.5°C
Temperature trend: +0.67°C/hour

Humidity mean:     71.3%
Humidity std:      11.2%
Humidity trend:    +2.1%/hour

Vibration mean:    1.25 m/s²
Vibration std:     1.8 m/s²
Vibration trend:   +0.35 m/s²/hour
```

### Root Cause Effects
1. **Cooling System Failure** → Temperature increase
2. **Poor Ventilation** → Humidity increase
3. **Thermal Expansion** → Mechanical stress → Vibration
4. **Bearing Heating** → Increased vibration amplitudes

### Alert Sequence
```
T1 (Hour 5):  WARNING - Temperature at 45°C (warning threshold)
T2 (Hour 5):  WARNING - Humidity at 80% (warning threshold)
T3 (Hour 6):  CRITICAL - Temperature at 52°C (alert threshold)
T4 (Hour 6):  CRITICAL - Humidity at 91% (alert threshold)
T5 (Hour 6):  CRITICAL - Vibration at 4.8 m/s² (alert threshold)
```

### Predictive Maintenance Insight
```cpp
// Future enhancement: ML analysis
pattern_recognized = "Bearing failure with environmental stress"
probability: 95%
recommended_action = "Immediate shutdown - bearing replacement"
estimated_time_to_failure = "< 30 minutes"
```

### Compound Alert
```json
{
  "timestamp": 1234567896,
  "type": 0x7B,
  "anomalies_present": [
    "ANOMALY_TEMP_HIGH",
    "ANOMALY_HUMIDITY_HIGH",
    "ANOMALY_VIBRATION_HIGH"
  ],
  "severity": "CRITICAL",
  "pattern": "Multi-parameter degradation detected",
  "recommended_action": "Shutdown for immediate maintenance"
}
```

---

## Scenario 6: Hysteresis in Action (Alert Jitter Prevention)

### Problem: Without Hysteresis
```
Temperature oscillates around threshold (49-51°C):
├─ T=49.8°C → Below 50°C → No alert → Alert cleared
├─ T=50.2°C → Above 50°C → ALERT! → Alert generated
├─ T=49.9°C → Below 50°C → No alert → Alert cleared
├─ T=50.1°C → Above 50°C → ALERT! → Alert generated
└─ (Many false alarms, overwhelming system)
```

### Solution: With Hysteresis (10% band)
```cpp
#define HYSTERESIS_BAND 0.9  // 90% of threshold

// Alert triggers at: 50.0°C
if (value >= 50.0) {
    state->in_alert = true;
}

// Alert clears only at: 50.0 * 0.9 = 45.0°C
else if (value < 45.0) {
    state->in_alert = false;
}
```

### Improved Behavior
```
Temperature with hysteresis:
├─ T=49.8°C → Below 45°C? No → No state change
├─ T=50.2°C → Above 50°C? Yes → in_alert = true (ALERT)
├─ T=49.9°C → Below 45°C? No → Keep in_alert = true (no alert clear)
├─ T=50.1°C → Above 50°C? Already true → No action
├─ T=46.0°C → Below 45°C? No → Keep in_alert = true
└─ T=44.8°C → Below 45°C? Yes → in_alert = false (alert cleared)
```

### Benefits
- Reduces MQTT message load by ~95%
- Prevents alert fatigue
- Improves system stability
- More reliable threshold crossing detection

---

## Scenario 7: Recovery After Network Outage

### Network Connectivity Loss
```
T+0s:     Connected - Sending telemetry
T+30s:    Network timeout - Alert queued
T+60s:    Attempting reconnection... (attempt 1/10)
T+90s:    Network reconnected!
```

### Message Buffering Strategy
```cpp
// Before reconnection
Alert 1: Queued (timestamp: T+30s)
Alert 2: Queued (timestamp: T+45s)
Alert 3: Queued (timestamp: T+60s)

// Total queued: 3 messages

// After reconnection
[MQTT] Publish alert 1: ANOMALY_TEMP_HIGH 51°C
[MQTT] Publish alert 2: ANOMALY_HUMIDITY_HIGH 92%
[MQTT] Publish alert 3: ANOMALY_VIBRATION_HIGH 5.2 m/s²
[SUCCESS] All 3 messages sent
```

### System Robustness
- Continues monitoring without network
- Queues up to 32 alert messages
- No data loss during outage
- Automatic retry on reconnection

---

## Testing Anomaly Scenarios

### Simulation Commands (Development)

```cpp
// To simulate temperature anomaly
dht22_state.temperature = 55.0f;  // Trigger alert

// To simulate vibration anomaly
mpu6050_state.accel_x = 3.5f;
mpu6050_state.accel_y = 3.0f;
// Magnitude = sqrt(12.25 + 9) ≈ 4.63 > 4.5 threshold

// To simulate sensor failure
dht22_state.error_count = DHT22_ERROR_THRESHOLD + 1;

// To simulate humidity drift (gradual)
for (int i = 0; i < 60; i++) {
    dht22_state.humidity += 0.5f;  // +30% over 60 cycles
    SensorManager_ReadDHT22(...);
}
```

### Production Testing
1. **Controlled Temperature Test**: Use heating element
2. **Mechanical Vibration Test**: Shake sensor assembly
3. **WiFi Dropout Test**: Disable WiFi for 5 minutes
4. **Sensor Disconnect Test**: Unplug I2C bus temporarily
5. **Load Test**: Run all tasks simultaneously

---

## Threshold Customization

### Runtime Configuration
```cpp
// Adjust thresholds via MQTT config topic
// factory/machine/unit01/config

{
  "command": "set_threshold",
  "param": "temp_alert_high",
  "value": 48.0
}

// System calls:
AnomalyDetection_SetThreshold(1, 48.0);  // Updates TEMP_ALERT_HIGH
```

### Persistent Storage (Future)
```cpp
// Save to NVS (Non-Volatile Storage)
nvs_set_float("config", "temp_alert_high", 48.0);
nvs_set_float("config", "vibration_alert", 4.8);
```

---

**Author**: Mohamed Moncef Amor  
**Last Updated**: 2026
