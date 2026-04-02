# System Architecture

## Overview

The Industrial Monitoring System (IMS) is a production-grade embedded firmware for real-time machine monitoring and predictive maintenance. It implements a modular architecture with clear separation of concerns using FreeRTOS for concurrent task management.

## Architecture Diagram

```
┌─────────────────────────────────────────────────────────────┐
│            INDUSTRIAL MONITORING SYSTEM (IMS)                │
│                      ESP32 / STM32                            │
└─────────────────────────────────────────────────────────────┘

┌──────────────────────────────────────────────────────────────┐
│                  FreeRTOS TASK LAYER                         │
├──────────────────────────────────────────────────────────────┤
│                                                               │
│  ┌────────────┐  ┌────────────┐  ┌────────────┐            │
│  │   CORE 0   │  │   CORE 1   │  │  SCHEDULER │            │
│  │  (Real-time)│ │(Communication)                │
│  └────────────┘  └────────────┘  │ Management │            │
│       |                   |       └────────────┘            │
└───────┼───────────────────┼───────────────────────────────────┘
        │                   │
        ↓                   ↓
    ┌─────────┐         ┌──────────────┐
    │  CORE0  │         │   CORE1      │
    │ Tasks   │         │ Tasks        │
    └─────────┘         └──────────────┘
        │                   │
        ├─[1] Sensor Task   ├─[1] WiFi Task
        ├─[2] Anomaly Task  └─[2] Comm Task
        └─ Queue Exchange


┌──────────────────────────────────────────────────────────────┐
│              MODULE LAYER (Firmware Components)               │
├──────────────────────────────────────────────────────────────┤
│                                                               │
│  ┌────────────────────┐  ┌──────────────────────┐           │
│  │  SENSOR_MANAGER    │  │  ANOMALY_DETECTION   │           │
│  ├────────────────────┤  ├──────────────────────┤           │
│  │ • DHT22 (Temp/Hum) │  │ • Threshold Check    │           │
│  │ • MPU6050 (Vibr)   │  │ • Hysteresis Logic   │           │
│  │ • Calibration      │  │ • Trending Analysis  │           │
│  │ • Health Status    │  │ • Statistical Calc   │           │
│  └────────────────────┘  └──────────────────────┘           │
│           ↓                        ↓                          │
│  ┌────────────────────┐  ┌──────────────────────┐           │
│  │   I2C Interface    │  │   Alert Generation   │           │
│  │   GPIO Driver      │  │   (Message Package)  │           │
│  └────────────────────┘  └──────────────────────┘           │
│                                                               │
│  ┌────────────────────────────────────────────┐             │
│  │  COMMUNICATION MODULE                      │             │
│  ├────────────────────────────────────────────┤             │
│  │ • WiFi Connection Management               │             │
│  │ • MQTT Client (PubSubClient)               │             │
│  │ • Message Queue & Buffering                │             │
│  │ • Reconnection Logic                       │             │
│  │ • Keep-Alive & Heartbeat                   │             │
│  └────────────────────────────────────────────┘             │
│           ↓                                                   │
│  ┌────────────────────────────────────────────┐             │
│  │   WiFi & MQTT Broker (Cloud)               │             │
│  └────────────────────────────────────────────┘             │
│                                                               │
└──────────────────────────────────────────────────────────────┘


┌──────────────────────────────────────────────────────────────┐
│              HARDWARE LAYER (Sensors & Boards)                │
├──────────────────────────────────────────────────────────────┤
│                                                               │
│  ┌──────────────────┐  ┌──────────────────┐                 │
│  │   DHT22 Sensor   │  │  MPU6050 Sensor  │                 │
│  │  (Temperature    │  │  (Accelerometer) │                 │
│  │   & Humidity)    │  │    - X axis      │                 │
│  │                  │  │    - Y axis      │                 │
│  │  GPIO Pin 19     │  │    - Z axis      │                 │
│  │  GPIO Pin 23 (PWR)                    │                 │
│  │                  │  │  I2C Bus:        │                 │
│  └──────────────────┘  │  - SDA: GPIO 21  │                 │
│                        │  - SCL: GPIO 22  │                 │
│                        │  - Addr: 0x68    │                 │
│                        └──────────────────┘                 │
│                                                               │
│  ┌──────────────────────────────────────────┐               │
│  │   WiFi (Integrated)                      │               │
│  │            +                             │               │
│  │   MQTT Broker (192.168.1.100:1883)       │               │
│  └──────────────────────────────────────────┘               │
│                                                               │
└──────────────────────────────────────────────────────────────┘


```

## Data Flow & Communication

### Message Queues

```
Sensor Data Flow:
└─ DHT22 & MPU6050 ─→ Sensor Manager ─→ [Sensor Queue] ─→ Anomaly Task
                      └─ Raw values

Alert Flow:
└─ [Anomaly Queue] ←─ Anomaly Task ←─ Anomaly Detection
   └─ AnomalyAlert struct (timestamp, type, value, threshold, description)

Communication Flow:
└─ Communication Task ─→ MQTT Client ─→ WiFi ─→ Broker
   ├─ Telemetry (5s interval)
   ├─ Alerts (immediate, high priority)
   └─ Status/Heartbeat (30s interval)
```

## Module Descriptions

### 1. **sensor_manager** Module
**Responsibility**: Hardware abstraction for sensors

**Key Functions**:
- `SensorManager_Init()` - Initialize both sensors
- `SensorManager_ReadDHT22()` - Read temperature/humidity
- `SensorManager_ReadMPU6050()` - Read acceleration vectors
- `SensorManager_CalculateVibrationMagnitude()` - Calculate vibration from 3-axis data
- `SensorManager_CalibrateMPU6050()` - Calibrate accelerometer at startup
- `SensorManager_GetHealthStatus()` - Return sensor health flags

**Data Structures**:
```cpp
// Sensor Data Packet (56 bytes)
struct SensorDataPacket {
    uint32_t timestamp;           // Seconds since boot
    float temperature;            // °C
    float humidity;               // %
    float accel_x, accel_y, accel_z;  // m/s²
    float vibration_magnitude;    // Combined magnitude
    uint16_t sensor_health;       // Status flags
    uint8_t anomaly_flags;        // Detected anomalies
};
```

**Error Handling**:
- Consecutive error threshold before marking sensor as failed
- Health status flags for each sensor
- Automatic recovery attempts

### 2. **anomaly_detection** Module
**Responsibility**: Threshold-based anomaly detection with trending

**Key Functions**:
- `AnomalyDetection_Analyze()` - Main analysis function
- `AnomalyDetection_CheckTemperature()` - Temperature thresholds
- `AnomalyDetection_CheckHumidity()` - Humidity thresholds
- `AnomalyDetection_CheckVibration()` - Vibration thresholds
- `AnomalyDetection_GetTrendMean()` - Statistics for predictive maintenance
- `AnomalyDetection_GetTrendStdDev()` - Variance trending
- `AnomalyDetection_SetThreshold()` - Dynamic threshold adjustment

**Detection Strategy**:
- **Hysteresis Logic**: 10% band to prevent alert jitter
  - Alert triggers at threshold
  - Clear only when below 90% of threshold
- **Trending**: 100-sample circular buffer for statistical analysis
- **Future-Ready**: Framework for ML-based prediction

**Anomaly Flags**:
```cpp
#define ANOMALY_TEMP_HIGH           (1 << 0)  // Temperature too high
#define ANOMALY_TEMP_LOW            (1 << 1)  // Temperature too low
#define ANOMALY_HUMIDITY_HIGH       (1 << 2)  // Humidity too high
#define ANOMALY_HUMIDITY_LOW        (1 << 3)  // Humidity too low
#define ANOMALY_VIBRATION_HIGH      (1 << 4)  // Vibration spike
#define ANOMALY_SENSOR_DHT_ERROR    (1 << 5)  // DHT22 failure
#define ANOMALY_SENSOR_MPU_ERROR    (1 << 6)  // MPU6050 failure
```

### 3. **communication** Module
**Responsibility**: WiFi and MQTT connectivity

**Key Functions**:
- `Communication_Init()` - Connect to WiFi and MQTT
- `Communication_SendTelemetry()` - Send sensor data
- `Communication_SendAlert()` - Send high-priority alerts
- `Communication_HandleKeepAlive()` - Maintain connection
- `Communication_Reconnect()` - Auto-reconnection logic

**Features**:
- **Message Buffering**: Queues messages if MQTT disconnected
- **Auto-Reconnection**: Up to 10 reconnect attempts
- **Keep-Alive**: Periodic heartbeat messages
- **Graceful Degradation**: System continues logging even without connection

**MQTT Topics**:
```
factory/machine/unit01/telemetry   ← Send sensor data (JSON)
factory/machine/unit01/alerts      ← Send anomaly alerts (JSON)
factory/machine/unit01/status      ← Send online/offline status
factory/machine/unit01/config      ← Receive configuration updates
```

## FreeRTOS Task Architecture

### Task Hierarchy

```
Priority Distribution (Lower number = Lower priority):
├─ [1] idle task (priority 0)
├─ [2] Communication tasks (priority 1) - Core 1
│   ├─ WiFi Task (TASK_PRIORITY_WIFI = 3)
│   └─ Comm Task (TASK_PRIORITY_COMMS = 1)
├─ [3] Sensor processing tasks (priority 2) - Core 0
│   ├─ Sensor Task (TASK_PRIORITY_SENSOR = 2)
│   └─ Anomaly Task (TASK_PRIORITY_ANOMALY = 2)
└─ [4] Timer interrupt (priority 24) - System
```

### Core Affinity (ESP32 Dual-Core)
- **Core 0**: Sensor reading, real-time anomaly detection
- **Core 1**: WiFi, MQTT, network communication

### Task Details

| Task | Core | Priority | Stack | Cycle | Purpose |
|------|------|----------|-------|-------|---------|
| WiFi | 1 | 3 | 4KB | 5000ms | Connection management |
| Sensor | 0 | 2 | 2KB | 500ms | Read DHT22, MPU6050 |
| Anomaly | 0 | 2 | 2KB | 1000ms | Threshold checking, trending |
| Comms | 1 | 1 | 3KB | 5000ms | MQTT telemetry/alerts |

## Synchronization Mechanisms

### Queues
```cpp
sensor_queue     → FIFO queue of SensorDataPacket structures
alert_queue      → FIFO queue of AnomalyAlert structures
```

### Mutexes
```cpp
system_mutex     → Protects system_state structure
```

### Critical Sections
- System health flag updates
- Statistics collection
- Counter increments

## Configuration System

All system parameters are centralized in `config.h`:

```cpp
// Hardware pins, thresholds, task priorities, buffer sizes
// MQTT connection details, sensor calibration values
// Logging levels and compilation options
```

**Key Configurations**:
- Threshold values: Temperature, humidity, vibration
- Task priorities and stack sizes
- Buffer capacities
- Debug logging verbosity
- WiFi SSID/password
- MQTT broker address

## Reliability Features

### Watchdog Timer
```cpp
#define WATCHDOG_TIMEOUT_S 30
// Resets system if no task completes in 30 seconds
```

### Health Monitoring
- Sensor error counters
- MQTT connection state tracking
- Task execution monitoring
- System statistics collection

### Error Recovery
- Automatic sensor retry
- MQTT auto-reconnection
- Graceful queue overflow handling
- Message buffering for offline scenarios

## Scalability & Extension Points

### For Predictive Maintenance
1. Trending buffer statistics available for ML inference
2. Threshold adjustment API for dynamic recalibration
3. Multi-parameter anomaly detection ready
4. Historical data collection infrastructure

### For Additional Sensors
1. Modular sensor interface (like sensor_manager)
2. Extended anomaly detection rules
3. Additional MQTT topics for new data
4. Increased buffer sizes if needed

### For Cloud Integration
1. Flexible MQTT topic structure
2. JSON payload format for easy parsing
3. Configurable broker endpoint
4. Message queue for offline-first operation

## Performance Metrics

### Latency
- Sensor read to alert: ~1-2 seconds
- MQTT publish: <100ms (network dependent)
- Anomaly detection: <50ms

### Memory Usage
- Firmware code: ~150KB
- Data structures: ~10KB
- Queue buffers: ~20KB
- Total (ESP32): Available in 320KB IRAM

### Power Consumption
- Idle: ~30mA (WiFi off)
- Active monitoring: ~100-150mA
- WiFi active: ~300-400mA
- MQTT publishing: ~400mA (peak)

## Security Considerations (For Production)

1. **WiFi Security**: Use WPA2-PSK or WPA3
2. **MQTT Security**: 
   - Use TLS/SSL (port 8883)
   - Client certificates for mutual authentication
   - Username/password authentication
3. **Firmware Security**:
   - Code signing for OTA updates
   - Secure boot (ESP32 feature)
   - Encrypted storage for credentials
4. **Network Isolation**: Monitor on private network

## Testing & Debugging

### Debug Output
```cpp
#define ENABLE_SERIAL_DEBUG 1           // Enable UART logging
#define ACTIVE_LOG_LEVEL LOG_LEVEL_INFO // Set verbosity
```

### Available Logs
- System initialization events
- Sensor reading values
- Anomaly detection events
- MQTT connection status
- Statistics and counters

### Monitor via Serial
```bash
# 115200 baud, 8N1
picocom /dev/ttyUSB0 -b 115200
```

## Future Enhancements

### Phase 2: Predictive Maintenance
- ML model for bearing failure prediction
- Temperature trend correlation
- Vibration signature analysis

### Phase 3: Advanced Features
- Multi-machine clustering
- Automated alert routing
- OTA firmware updates
- Parameter auto-tuning

### Phase 4: Enterprise Integration
- Historical data archival
- Real-time dashboards
- Alert notification (email, SMS)
- Compliance reporting

---

**Author**: Mohamed Moncef Amor  
**Version**: 1.0.0  
**Last Updated**: 2026
