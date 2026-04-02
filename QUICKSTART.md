# Quick Start Guide

## 5-Minute Setup

### Step 1: Hardware Assembly (5 min)

**Connect sensors to ESP32:**

```
DHT22 Sensor:
  - VCC        → 3.3V
  - GND        → GND
  - DATA       → GPIO 19
  - (Power PIN → GPIO 23)

MPU6050 Sensor:
  - VCC        → 3.3V
  - GND        → GND
  - SDA        → GPIO 21
  - SCL        → GPIO 22
  - INT        → (Optional, not used in v1.0)
```

### Step 2: WiFi Configuration (2 min)

Edit `firmware/include/config.h`:

```cpp
#define WIFI_SSID           "YourNetworkName"
#define WIFI_PASSWORD       "YourPassword123"
#define MQTT_BROKER_IP      "192.168.1.100"  // Your MQTT broker
#define MQTT_BROKER_PORT    1883
```

### Step 3: Build & Upload (5 min)

**Option A: Using ESP-IDF**
```bash
idf.py -p /dev/ttyUSB0 flash
idf.py -p /dev/ttyUSB0 monitor
```

**Option B: Using Arduino IDE**
1. Paste `main.cpp` into Arduino IDE
2. Click Upload (Ctrl+U)
3. Open Serial Monitor (Ctrl+Shift+M)

**Option C: Using CMake**
```bash
mkdir build && cd build
cmake .. && cmake --build .
```

### Step 4: Verify Operation (Interactive)

Watch for this in serial monitor:

```
=====================================
Industrial Monitoring System v1.0
Author: Mohamed Moncef Amor
Platform: ESP32
=====================================

[INFO] WiFi Task started
[INFO] Sensor Task started
[INFO] Calibrating accelerometer...
[SENSOR] T=28.5°C H=55.0% Vib=0.45m/s²
```

### Step 5: Set Up MQTT Monitoring (2 min)

**On your MQTT Broker Machine:**

```bash
# Start mosquitto_sub to see messages
mosquitto_sub -h 192.168.1.100 -t "factory/machine/unit01/#"

# You should see:
factory/machine/unit01/telemetry {"timestamp":123...
factory/machine/unit01/status {"status":"online"...
```

**Done! ✓**

---

## Testing Anomalies

### Trigger Temperature Alert

```
Action: Heat the DHT22 sensor
Expected: Alert on MQTT within 2 seconds
Command: mosquitto_sub -h 192.168.1.100 -t "factory/machine/unit01/alerts"
```

### Trigger Vibration Alert

```
Action: Tap/shake the MPU6050 sensor
Expected: Vibration spike detected and alert published
Log: [SENSOR] Vib=5.8m/s² → [ANOMALY] Excessive vibration
```

### Trigger Network Recovery

```
Action: Disconnect WiFi, wait 10 seconds, reconnect
Expected: System buffers messages and sends on reconnection
```

---

## Common Configurations

### Factory Floor (High Vibration Environment)

```cpp
#define VIBRATION_WARNING   1.5f  // More sensitive
#define VIBRATION_ALERT     3.0f
#define SENSOR_SAMPLING_RATE_MS 250  // More frequent reads
```

### Server Room (Stable Environment)

```cpp
#define TEMP_ALERT_HIGH     35.0f  // Lower threshold
#define TEMP_ALERT_LOW      15.0f
#define HUMIDITY_ALERT_HIGH 50.0f  // Low humidity OK
#define HUMIDITY_ALERT_LOW  10.0f
```

### Cold Storage

```cpp
#define TEMP_ALERT_HIGH     10.0f  // Very specific
#define TEMP_ALERT_LOW      -25.0f
#define TEMP_WARNING_HIGH   5.0f
#define TEMP_WARNING_LOW    -20.0f
```

---

## Monitoring Dashboard (Optional)

### Setup Node-RED Dashboard

1. Install Node-RED on your broker machine:
```bash
npm install -g node-red
npm install node-red-dashboard
node-red
```

2. Access http://localhost:1880

3. Import example flow (from Node-RED library):
   - MQTT input → factory/machine/unit01/telemetry
   - Extract JSON values
   - Display on gauge/chart
   - Save alerts to database

---

## Troubleshooting

### "DHT22 not reading"
```
✓ Check GPIO 19 connection
✓ Verify 3.3V power
✓ Add 4.7kΩ pull-up resistor on data line
✓ Replace sensor if week old (DHT22 lifespan ~5 years)
```

### "MQTT not connecting"
```
✓ Check IP address (ping test)
✓ Verify firewall allows port 1883
✓ Check MQTT broker is running: systemctl status mosquitto
✓ Verify WiFi network name/password
```

### "Excessive alerts"
```
Solution: Add hysteresis or increase thresholds
#define VIBRATION_WARNING   2.8f  // Previously 2.5f
#define VIBRATION_ALERT     4.8f  # Previously 4.5f
```

---

## Next Steps

1. **Production Deployment**
   - Set up TLS/SSL for MQTT
   - Configure authentication
   - Deploy on-premise or cloud broker

2. **Data Analytics**
   - Set up InfluxDB for time-series data
   - Create Grafana dashboards
   - Analyze trends over time

3. **Predictive Maintenance**
   - Collect 1000+ readings from healthy machine
   - Train ML model for anomaly detection
   - Implement automated alerts

4. **Integration**
   - Connect to ERP/MES system
   - Send alerts to maintenance team
   - Track equipment lifecycle

---

## Additional Resources

- Full documentation: See [README.md](../README.md)
- Architecture details: See [ARCHITECTURE.md](ARCHITECTURE.md)
- Real-world scenarios: See [ANOMALY_SCENARIOS.md](ANOMALY_SCENARIOS.md)
- Build instructions: See [BUILD.md](BUILD.md)
- API reference: Check inline code documentation

---

**Author**: Mohamed Moncef Amor  
**Last Updated**: April 2, 2026
