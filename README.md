# Industrial Monitoring System (IMS)

A production-grade embedded firmware for real-time machine monitoring and predictive maintenance using ESP32/STM32 microcontrollers.

## Table of Contents

- [Features](#features)
- [Architecture](#architecture)
- [Hardware Requirements](#hardware-requirements)
- [Installation & Setup](#installation--setup)
- [Configuration](#configuration)
- [Anomaly Detection](#anomaly-detection)
- [MQTT Topics](#mqtt-topics)
- [API Reference](#api-reference)
- [Extensions & Predictive Maintenance](#extensions--predictive-maintenance)
- [Troubleshooting](#troubleshooting)
- [Author](#author)
- [License](#license)

---

## Features

### Core Monitoring
✅ **Real-time Sensor Reading**
- Temperature and humidity monitoring (DHT22)
- 3-axis vibration/acceleration sensing (MPU6050)
- Automatic sensor calibration
- Health status monitoring

✅ **Advanced Anomaly Detection**
- Threshold-based detection with hysteresis
- Multi-parameter anomaly analysis
- Trending and statistical analysis for predictive maintenance
- Hysteresis logic to prevent alert jitter
- Dynamic threshold adjustment capability

✅ **Reliable Communication**
- WiFi connectivity with auto-reconnection
- MQTT pub/sub with message buffering
- Graceful offline operation
- Keep-alive and heartbeat monitoring
- Comprehensive error handling

✅ **Production-Grade Architecture**
- Modular, clean C++ design
- FreeRTOS dual-core task management
- Inter-process communication via queues
- Thread-safe critical sections
- Comprehensive logging and debugging

### Industrial Features
✅ **Extensible Design**
- Ready for predictive maintenance ML models
- Configurable thresholds
- OTA update framework
- Custom alert routing

✅ **Reliability**
- Watchdog timer protection
- Sensor error recovery
- Message persistence during outages
- Health monitoring and diagnostics

---

## Architecture

The system is organized into three main layers:

```
┌─────────────────────────────────────────────────────┐
│         FreeRTOS Task Layer (4 Tasks)               │
│  WiFi  │  Sensor  │  Anomaly  │  Communication      │
└─────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────┐
│      Module Layer (3 Modules + Config)              │
│  Sensor Manager │ Anomaly Detection │ Communication │
└─────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────┐
│     Hardware Layer (Sensors + WiFi)                 │
│  DHT22  │  MPU6050  │  ESP32  │  WiFi + MQTT        │
└─────────────────────────────────────────────────────┘
```

### Key Components

1. **sensor_manager** - Hardware abstraction for DHT22 and MPU6050
2. **anomaly_detection** - Threshold-based anomaly detection with trending
3. **communication** - WiFi/MQTT connectivity with auto-reconnection
4. **main.cpp** - FreeRTOS tasks orchestration

For detailed architecture, see [ARCHITECTURE.md](docs/ARCHITECTURE.md)

---

## Hardware Requirements

### Microcontroller
- **ESP32** (primary target) - Dual-core, WiFi built-in, 4MB PSRAM
- **STM32** - With external WiFi module (future support)

### Sensors
| Component | Model | Interface | Purpose |
|-----------|-------|-----------|---------|
| Temperature/Humidity | DHT22 | GPIO 19 + Power GPIO 23 | Environmental monitoring |
| Accelerometer | MPU6050 | I2C (SDA: GPIO 21, SCL: GPIO 22) | Vibration detection |

### Communication
- WiFi (Built-in ESP32)
- MQTT Broker (192.168.1.100:1883)

### Power Requirements
- Operating voltage: 3.3V
- Current consumption:
  - Idle: ~30 mA
  - Active: 100-150 mA
  - WiFi transmitting: 300-400 mA

### Pin Configuration (ESP32)

```
┌─────────────────────────────────────────┐
│         ESP32 Pin Assignments            │
├──────┬──────────┬──────────┬─────────────┤
│ Pin  │ Function │ Sensor   │ Description │
├──────┼──────────┼──────────┼─────────────┤
│ 19   │ GPIO     │ DHT22    │ Data line   │
│ 21   │ I2C SDA  │ MPU6050  │ Clock       │
│ 22   │ I2C SCL  │ MPU6050  │ Data        │
│ 23   │ GPIO     │ DHT22    │ Power ctrl  │
│ GND  │ Ground   │ Both     │ Reference   │
│ 3.3V │ Power    │ Both     │ Supply      │
└──────┴──────────┴──────────┴─────────────┘
```

---

## Installation & Setup

### Prerequisites
- ESP-IDF v4.4+ or Arduino IDE
- Python 3.8+
- CMake 3.5+
- Git

### Option 1: Using ESP-IDF

```bash
# Clone repository
git clone https://github.com/yourusername/ims.git
cd ims

# Set up ESP-IDF environment
export IDF_PATH=/path/to/esp-idf
source $IDF_PATH/export.sh

# Configure your board
idf.py set-target esp32

# Build firmware
idf.py build

# Flash to device
idf.py -p /dev/ttyUSB0 flash

# Monitor serial output
idf.py -p /dev/ttyUSB0 monitor
```

### Option 2: Using Arduino IDE

```
1. Add ESP32 board support:
   - File → Preferences → Additional Board URLs
   - Add: https://dl.espressif.com/dl/package_esp32_index.json

2. Install ESP32 core:
   - Tools → Board → Board Manager
   - Search "ESP32" and install

3. Open: firmware/src/main.cpp

4. Configure WiFi in config.h:
   #define WIFI_SSID        "YourSSID"
   #define WIFI_PASSWORD    "YourPassword"

5. Upload to board
   - Select Tools → Board: ESP32 Dev Module
   - Select Tools → Port: /dev/ttyUSB0
   - Upload
```

### Option 3: Using CMake (Simulation/Testing)

```bash
# Create build directory
mkdir build && cd build

# Configure for host platform
cmake -DPLATFORM=ESP32 -DENABLE_TESTS=ON ..

# Build
cmake --build .

# Run tests (if implemented)
ctest
```

---

## Configuration

All system parameters are defined in `firmware/include/config.h`

### WiFi Settings
```cpp
#define WIFI_SSID           "YOUR_SSID"
#define WIFI_PASSWORD       "YOUR_PASSWORD"
```

### MQTT Broker
```cpp
#define MQTT_BROKER_IP      "192.168.1.100"
#define MQTT_BROKER_PORT    1883
#define MQTT_BASE_TOPIC     "factory/machine/unit01"
```

### Anomaly Thresholds
```cpp
// Temperature (°C)
#define TEMP_WARNING_HIGH   45.0f
#define TEMP_ALERT_HIGH     50.0f
#define TEMP_WARNING_LOW    5.0f
#define TEMP_ALERT_LOW      0.0f

// Humidity (%)
#define HUMIDITY_WARNING_HIGH   80.0f
#define HUMIDITY_ALERT_HIGH     90.0f
#define HUMIDITY_WARNING_LOW    30.0f
#define HUMIDITY_ALERT_LOW      20.0f

// Vibration (m/s²)
#define VIBRATION_WARNING   2.5f
#define VIBRATION_ALERT     4.5f
```

### Task Configuration
```cpp
// Priorities (0-24, higher = higher priority)
#define TASK_PRIORITY_WIFI      (tskIDLE_PRIORITY + 3)
#define TASK_PRIORITY_SENSOR    (tskIDLE_PRIORITY + 2)
#define TASK_PRIORITY_ANOMALY   (tskIDLE_PRIORITY + 2)
#define TASK_PRIORITY_COMMS     (tskIDLE_PRIORITY + 1)

// Cycle times (milliseconds)
#define SENSOR_SAMPLING_RATE_MS     500
#define ANOMALY_CHECK_INTERVAL_MS   1000
#define TELEMETRY_SEND_INTERVAL_MS  5000
```

---

## Anomaly Detection

### Detection Types

**1. Temperature Anomalies**
- High temperature alert: Possible overheating
- Low temperature alert: Cooling system failure
- Hysteresis: 10% band prevents jitter

**2. Humidity Anomalies**
- High humidity: Condensation risk, component corrosion
- Low humidity: Electrostatic risk

**3. Vibration Anomalies**
- Excessive vibration: Bearing failure, imbalance
- Trending: Statistical analysis for predictive maintenance

### Detection Mechanism

```cpp
// Hysteresis Example
if (temp >= 50°C) {
    ALERT = true;  // Trigger on 50°C
}
else if (temp < 45°C) {
    ALERT = false; // Clear only on 45°C (90% of threshold)
}
// Temperature between 45-50°C maintains state
```

### Example Anomalies

**Scenario 1: Bearing Temperature**
```
Timeline:
T+0min:   28°C, Normal
T+5min:   35°C, Normal
T+10min:  42°C, Warning threshold
T+15min:  51°C, ALERT! Possible overheating
```

**Scenario 2: Vibration Spike**
```
Timeline:
T+0sec:   0.4 m/s², Normal
T+1sec:   5.8 m/s², ALERT! Possible bearing failure
```

**Scenario 3: Combined Failure**
```
Temperature: 52°C (ALERT)
Humidity:    91% (ALERT)
Vibration:   4.8 m/s² (ALERT)
→ Pattern suggests bearing failure with environmental stress
```

For detailed scenarios, see [ANOMALY_SCENARIOS.md](docs/ANOMALY_SCENARIOS.md)

---

## MQTT Topics

### Publishing (Device → Broker)

#### Telemetry Data (every 5 seconds)
```
Topic: factory/machine/unit01/telemetry

Payload:
{
  "timestamp": 1234567890,
  "temperature": 28.5,
  "humidity": 55.2,
  "vibration_x": 0.12,
  "vibration_y": 0.08,
  "vibration_z": 9.81,
  "mag": 9.82,
  "health": 0x000f,
  "anomalies": 0x00
}
```

#### Anomaly Alerts (immediate)
```
Topic: factory/machine/unit01/alerts

Payload:
{
  "timestamp": 1234567890,
  "type": 0x01,
  "value": 51.2,
  "threshold": 50.0,
  "severity": "CRITICAL"
}
```

#### Status/Heartbeat (every 30 seconds)
```
Topic: factory/machine/unit01/status

Payload:
{
  "status": "online",
  "timestamp": 1234567890
}
```

### Subscribing (Broker → Device)

#### Configuration Updates
```
Topic: factory/machine/unit01/config

Expected Payload:
{
  "command": "set_threshold",
  "param": "temp_alert_high",
  "value": 48.0
}
```

---

## API Reference

### Sensor Manager

```cpp
// Initialization
bool SensorManager_Init(void);
bool SensorManager_Deinit(void);
bool SensorManager_IsReady(void);

// Reading sensors
bool SensorManager_ReadDHT22(float *temperature, float *humidity);
bool SensorManager_ReadMPU6050(float *accel_x, float *accel_y, float *accel_z);

// Processing
float SensorManager_CalculateVibrationMagnitude(float accel_x, float accel_y, float accel_z);
bool SensorManager_CalibrateMPU6050(void);

// Status
uint16_t SensorManager_GetHealthStatus(void);
void SensorManager_ResetErrorCounters(void);
```

### Anomaly Detection

```cpp
// Core function
bool AnomalyDetection_Init(void);
int AnomalyDetection_Analyze(const SensorDataPacket *data, 
                              uint8_t *anomalies, 
                              AnomalyAlert *alert);

// Individual checks
bool AnomalyDetection_CheckTemperature(float temperature, uint8_t *anomaly_flags);
bool AnomalyDetection_CheckHumidity(float humidity, uint8_t *anomaly_flags);
bool AnomalyDetection_CheckVibration(float vibration_magnitude, uint8_t *anomaly_flags);

// Configuration & trending
bool AnomalyDetection_SetThreshold(uint8_t param_id, float value);
float AnomalyDetection_GetThreshold(uint8_t param_id);
float AnomalyDetection_GetTrendMean(void);
float AnomalyDetection_GetTrendStdDev(void);
void AnomalyDetection_Reset(void);
```

### Communication

```cpp
// Connection management
bool Communication_Init(void);
bool Communication_Deinit(void);
CommunicationStatus Communication_GetStatus(void);
bool Communication_IsMQTTConnected(void);

// Data transmission
bool Communication_SendTelemetry(const SensorDataPacket *data);
bool Communication_SendAlert(const AnomalyAlert *alert);
bool Communication_PublishStatus(bool online);

// Keep-alive & recovery
bool Communication_HandleKeepAlive(void);
bool Communication_Reconnect(void);
uint16_t Communication_GetReconnectAttempts(void);

// Utilities
const char *Communication_GetLastError(void);
bool Communication_Subscribe(const char *topic);
uint16_t Communication_GetQueueSize(void);
```

---

## Extensions & Predictive Maintenance

### Ready-to-Implement Features

**1. Trending Analysis**
```cpp
// Statistics available for ML
float mean = AnomalyDetection_GetTrendMean();
float stddev = AnomalyDetection_GetTrendStdDev();

// Detect degrading patterns
if (mean_increases_over_time && stddev_increases) {
    // Equipment wear detected
}
```

**2. Dynamic Threshold Adjustment**
```cpp
// Runtime reconfiguration via MQTT
AnomalyDetection_SetThreshold(1, 48.0);  // Lower temp alert
AnomalyDetection_SetThreshold(2, 5.2);   // Increase vibration alert
```

**3. Multi-Parameter Pattern Detection**
```cpp
// Combine multiple sensors for diagnosis
if (temp_rising && humidity_rising && vibration_rising) {
    // Pattern: Cooling failure with bearing stress
    pattern = PATTERN_COOLING_BEARING_FAILURE;
}
```

**4. Offline Data Logging**
```cpp
// Continue monitoring without network
// Historical data stored in SPIFFS or SD card
// Sync to cloud on reconnection
```

### Predictive Maintenance Pipeline

```
Phase 1: Baseline Learning
├─ Collect 1000+ sensor readings from healthy machine
├─ Establish mean, std deviation, trending patterns
└─ Train anomaly thresholds

Phase 2: Pattern Recognition (Current)
├─ Real-time threshold-based detection
├─ Hysteresis logic for stability
└─ Statistical trending

Phase 3: Predictive Models (Future)
├─ ML model for early failure detection
├─ Time-to-failure estimation
├─ Maintenance scheduling optimization
└─ Prevent catastrophic failures

Phase 4: Cloud Integration
├─ Historical data archival
├─ Cross-machine trend analysis
├─ Fleet-wide health dashboard
└─ Centralized alert management
```

---

## Troubleshooting

### Connection Issues

**WiFi Won't Connect**
```
1. Check SSID and password in config.h
2. Verify WiFi network accessibility from device location
3. Check WiFi signal strength (RSSI)
4. Enable debug logging:
   #define ACTIVE_LOG_LEVEL LOG_LEVEL_DEBUG
5. Monitor serial output for connection attempts
```

**MQTT Keep-Alive Failing**
```
1. Verify MQTT broker is running and accessible
2. Check broker IP and port in config
3. Verify network connectivity (test with ping)
4. Check firewall rules
5. Monitor MQTT broker logs
```

### Sensor Issues

**DHT22 Not Reading**
```
1. Verify GPIO 19 connection (data line)
2. Check GPIO 23 connection (power control)
3. Verify DHT22 power supply (3.3V)
4. Check for proper pull-up resistor (4.7kΩ)
5. Replace sensor if defective
```

**MPU6050 Not Reading**
```
1. Verify I2C connections:
   - GPIO 21: SDA line
   - GPIO 22: SCL line
2. Check I2C address: 0x68 (or 0x69 if AD0 is HIGH)
3. Verify power supply: 3.3V
4. Check for I2C bus conflicts
5. Run I2C scanner to verify device detection
```

### Performance Issues

**High Latency**
```
1. Check task priorities and stack usage
2. Increase sensor sampling priority
3. Verify MQTT broker responsiveness
4. Monitor WiFi signal quality
5. Check for memory leaks or buffer overflow
```

**Excessive Alert Generation**
```
Problem: Too many alerts sent
Solution:
1. Enable hysteresis (already enabled by default)
2. Increase threshold bands
3. Adjust alert cooldown period
4. Filter duplicate alerts in communication task
```

### Memory Issues

**Stack Overflow on Sensor Task**
```
1. Check task stack size: TASK_STACK_SENSOR (2048 bytes)
2. Profile function stack usage
3. Use -fstack-usage compiler flag
4. Reduce local buffer sizes in functions
```

---

## Monitoring & Debugging

### Serial Monitor

```bash
# 115200 baud, 8N1
picocom /dev/ttyUSB0 -b 115200

# Or using miniterm.py (python-serial)
python -m serial.tools.miniterm /dev/ttyUSB0 115200

# Expected output:
[INFO] WiFi Task started
[INFO] Sensor Task started
[INFO] Calibrating accelerometer...
[SENSOR] T=28.5°C H=55.0% Vib=0.45m/s²
[INFO] All tasks created - scheduler running
```

### Log Levels

```cpp
#define ACTIVE_LOG_LEVEL LOG_LEVEL_INFO  // Default

// Available levels:
LOG_LEVEL_DEBUG   → All messages
LOG_LEVEL_INFO    → Info and above
LOG_LEVEL_WARNING → Warnings and above
LOG_LEVEL_ERROR   → Errors only
```

### MQTT Topic Monitoring

```bash
# Using mosquitto_sub
mosquitto_sub -h 192.168.1.100 -t "factory/machine/unit01/#"

# Using Python paho-mqtt
python -c "
import paho.mqtt.subscribe as subscribe
for msg in subscribe.messages(topics=['factory/machine/unit01/#'],
                              hostname='192.168.1.100'):
    print(msg.topic, msg.payload)
"
```

---

## Project Structure

```
Industrial Monitoring System/
├── firmware/
│   ├── include/
│   │   ├── config.h                 # All system configuration
│   │   ├── sensor_manager.h         # Sensor interface
│   │   ├── anomaly_detection.h      # Anomaly detection
│   │   └── communication.h          # WiFi/MQTT interface
│   └── src/
│       ├── main.cpp                 # FreeRTOS tasks
│       ├── sensor_manager.cpp       # Sensor implementation
│       ├── anomaly_detection.cpp    # Anomaly detection logic
│       └── communication.cpp        # MQTT communication
├── docs/
│   ├── ARCHITECTURE.md              # Detailed architecture
│   ├── ANOMALY_SCENARIOS.md         # Real-world scenarios
│   └── README.md                    # This file
├── images/
│   └── (Architecture diagrams)
├── CMakeLists.txt                   # Build configuration
├── .gitignore
└── LICENSE

```

---

## Building & Compilation

### Using CMake

```bash
# Create build directory
mkdir build && cd build

# Configure
cmake -DPLATFORM=ESP32 -DENABLE_DOCS=ON ..

# Build
cmake --build .

# Install
cmake --install .
```

### Using ESP-IDF Build System

```bash
# Configure
idf.py set-target esp32

# Build
idf.py build

# Build specific target
idf.py build ims_firmware

# Size analysis
size-esp32-idf build/ims_firmware.elf
```

---

## Performance Characteristics

### Latency
| Operation | Latency |
|-----------|---------|
| Sensor read to alert | 1-2 seconds |
| Alert to MQTT publish | <100ms (network dependent) |
| Anomaly detection cycle | <50ms |
| Threshold check | <10ms |

### Memory Usage
| Component | Usage |
|-----------|-------|
| Firmware code | ~150 KB |
| Data structures | ~10 KB |
| Queues & buffers | ~20 KB |
| **Total** | **~180 KB** |

### Power Consumption
| State | Current |
|-------|---------|
| Idle (WiFi off) | ~30 mA |
| Active monitoring | ~100-150 mA |
| WiFi active | ~300-400 mA |
| MQTT transmitting | ~400 mA (peak) |

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0.0 | 2026-04-02 | Initial release |
| | | • Core monitoring system |
| | | • MQTT integration |
| | | • Anomaly detection |
| | | • Predictive maintenance framework |

---

## Contributing

Contributions are welcome! Please follow these guidelines:

1. Fork the repository
2. Create feature branch (`git checkout -b feature/new-sensor`)
3. Implement changes with comments
4. Add documentation
5. Test on hardware
6. Submit pull request

---

## Security & Safety

### Network Security
- Use WPA2/WPA3 for WiFi
- MQTT TLS/SSL for production
- Client certificates recommended
- Username/password authentication

### System Safety
- Watchdog timer prevents hangs
- Sensor error recovery mechanisms
- Message buffering for offline resilience
- Gradual threshold hysteresis

### Data Integrity
- Sensor validation checks
- CRC for MQTT messages
- Timestamp verification
- Health status monitoring

---

## Future Roadmap

### Q2 2026
- [ ] Predictive maintenance ML models
- [ ] Multi-machine clustering
- [ ] OTA firmware updates
- [ ] Cloud dashboard integration

### Q3 2026
- [ ] Additional sensor support (pressure, acoustic)
- [ ] Data logging to SD card
- [ ] Real-time analytics engine
- [ ] Custom alert routing

### Q4 2026
- [ ] Enterprise REST API
- [ ] Compliance reporting (ISO 13849-1)
- [ ] Mobile app for alerts
- [ ] Distributed edge computing

---

## Support & Resources

- **Documentation**: See [docs/](docs/) directory
- **Issue Tracking**: GitHub Issues
- **Discussion Forum**: GitHub Discussions
- **Email Support**: support@example.com

---

## 👤 Author

Developed by Mohamed Moncef Amor

- GitHub: [@mohamedmoncef](https://github.com/mohamedmoncef)
- Email: contact@example.com
- Website: https://example.com

---

## 📜 License

All rights reserved © Mohamed Moncef Amor

This project is provided as-is for evaluation and development purposes. Commercial use requires explicit permission from the copyright holder.

### License Summary

| Aspect | Terms |
|--------|-------|
| Usage | Restricted |
| Modification | Allowed for personal/development use |
| Distribution | Prohibited without permission |
| Commercial | Requires explicit license agreement |
| Warranty | None provided (as-is) |

For licensing inquiries, contact: license@example.com

---

## Acknowledgments

- ESP-IDF team for excellent embedded platform
- FreeRTOS community for robust real-time OS
- PubSubClient library for MQTT support
- Espressif for ESP32 hardware documentation

---

## Disclaimer

This firmware is provided for educational and industrial monitoring purposes. Users are responsible for:
- Proper platform configuration
- Safe deployment practices
- Compliance with local regulations
- System integration and testing

The author assumes no liability for equipment damage, data loss, or accidents resulting from use of this software.

---

**Last Updated**: April 2, 2026  
**Version**: 1.0.0  
**Status**: Production-Ready
