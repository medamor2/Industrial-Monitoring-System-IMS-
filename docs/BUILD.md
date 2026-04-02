# Build Guide

## Quick Start

### 1. Local Build (Simulation on Host)

```bash
cd Industrial\ Monitoring\ System
mkdir build && cd build

# Configure for your system
cmake ..

# Build
cmake --build .

# Run (if executable created)
./ims_sim
```

### 2. ESP32 Build with ESP-IDF

#### Install ESP-IDF

```bash
# Clone ESP-IDF repository
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf

# Install dependencies
python -m pip install --upgrade pip
pip install -r requirements.txt

# Set up environment
source export.sh
```

#### Build for ESP32

```bash
cd Industrial\ Monitoring\ System

# Create build directory
idf.py build -B build_esp32

# Flash to device
idf.py -p /dev/ttyUSB0 flash

# Monitor
idf.py -p /dev/ttyUSB0 monitor
```

### 3. Arduino IDE Method

**Setup Instructions:**

1. Open Arduino IDE
2. Go to: File → Preferences
3. Add to "Additional Boards Manager URLs":
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```

4. Install ESP32 Board:
   - Tools → Board → Board Manager
   - Search: "esp32"
   - Install by Espressif Systems

5. Create Project:
   - Sketch → New
   - Copy `firmware/src/main.cpp` into sketch
   - Include all `.h` files from `firmware/include/`

6. Configure:
   - Edit `firmware/include/config.h` with your WiFi credentials
   - Tools → Board: "ESP32 Dev Module"
   - Tools → Upload Speed: 921600
   - Tools → Port: Select your port

7. Compile & Upload:
   - Sketch → Upload (Ctrl+U)
   - Monitor: Tools → Serial Monitor (115200 baud)

## Compilation Options

### Build Variants

```bash
# Debug build with symbols
cmake -DCMAKE_BUILD_TYPE=Debug ..

# Release build optimized
cmake -DCMAKE_BUILD_TYPE=Release ..

# With tests
cmake -DENABLE_TESTS=ON ..

# With documentation
cmake -DENABLE_DOCS=ON ..
```

### Compiler Flags

**Additional C Flags:**
```bash
-Wall -Wextra -Wpedantic    # Warnings
-O2                          # Optimization level
-g                          # Debug symbols
-std=c99                    # C standard
```

**Additional C++ Flags:**
```bash
-std=c++11                  # C++ standard
-fno-exceptions             # No exceptions (save space)
-fno-rtti                   # No RTTI (save space)
```

## Dependency Installation

### Linux/Ubuntu

```bash
# Build tools
sudo apt-get install -y build-essential cmake git

# Python dependencies
sudo apt-get install -y python3 python3-pip python3-venv

# Serial tools
sudo apt-get install -y picocom minicom

# For STM32 support (future)
sudo apt-get install -y stm32cubemx arm-none-eabi-gcc

# Optional: Doxygen documentation
sudo apt-get install -y doxygen graphviz
```

### macOS

```bash
# Homebrew
brew install cmake git python3

# Serial tools
brew install picocom minicom

# Build tools
xcode-select --install

# Optional: Doxygen
brew install doxygen graphviz
```

### Windows

```bash
# Install Git Bash or WSL2

# Using pip (in Python 3 environment)
pip install cmake esptool

# Download esp-idf from:
# https://github.com/espressif/esp-idf/releases
```

## Flashing & Monitoring

### Flashing Firmware

```bash
# Using esptool.py (most reliable)
python -m esptool --port /dev/ttyUSB0 write_flash 0x1000 firmware.bin

# Using idf.py
idf.py -p /dev/ttyUSB0 flash

# Using Arduino IDE
# Sketch → Upload (Ctrl+U)
```

### Serial Monitoring

```bash
# Using picocom
picocom /dev/ttyUSB0 -b 115200

# Using minicom
minicom -D /dev/ttyUSB0 -b 115200

# Using Python pyserial
python -m serial.tools.miniterm /dev/ttyUSB0 115200

# Using esptool
esptool.py --port /dev/ttyUSB0 read_flash

# Using idf.py
idf.py -p /dev/ttyUSB0 monitor
```

## Troubleshooting Build Issues

### CMake Configuration Issues

```bash
# CMake not found
sudo apt-get install cmake  # Linux
brew install cmake          # macOS

# Clear CMake cache
rm -rf build
mkdir build && cd build
cmake ..
```

### Compiler Errors

```bash
# C++11 required
# Add to CMakeLists.txt:
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Undefined reference errors
# Link required libraries:
target_link_libraries(imslib PRIVATE m)  # Link math library
```

### ESP-IDF Build Fails

```bash
# Ensure correct target set
idf.py set-target esp32

# Clean build
idf.py fullclean
idf.py build

# Check Python version (needs 3.6+)
python --version

# Verify environment
source $IDF_PATH/export.sh
```

## Testing & Validation

### Unit Tests (Future Implementation)

```bash
# Build with tests enabled
cmake -DENABLE_TESTS=ON ..
cmake --build .

# Run tests
ctest --output-on-failure
```

### Integration Testing

```bash
# Hardware self-test
1. Connect sensors per pin configuration
2. Monitor serial output
3. Verify sensor readings print correctly
4. Confirm MQTT connection attempts
5. Check alert generation at thresholds
```

### Validation Checklist

```
□ Firmware compiles without errors
□ Serial monitor shows initialization messages
□ DHT22 readings appear (T and H values)
□ MPU6050 readings appear (acceleration values)
□ WiFi connection attempted
□ MQTT connection logs appear
□ Alerts trigger at configured thresholds
□ MQTT messages received on broker
□ System recovers from sensor errors
□ Watchdog operates correctly
```

## Memory Analysis

### Size Report

```bash
# Get detailed size information
arm-none-eabi-size -A build/ims_firmware.elf

# Output example:
# section        size      addr
# .text         150000   0x1000
# .data           5000  0x40000000
# .bss            8000  0x40005000
# .rodata        12000   0x2000
```

### Stack Usage

```bash
# Compile with stack analysis
cmake . -DCMAKE_CXX_FLAGS="-fstack-usage"
cmake --build .

# Analyze *.su files
cat *.su | sort -k2 -n
```

## Optimization Tips

### Code Optimization

```cpp
// Use const references to avoid copies
bool read_dht(const SensorDataPacket& packet);

// Use inline for small functions
inline float calc_magnitude(float x, float y, float z) {
    return sqrt(x*x + y*y + z*z);
}

// Reduce string operations
const char* msg = "Error";  // Instead of string concatenation

// Use bitmasks instead of multiple bools
uint8_t flags = (1 << 0) | (1 << 2);  // More efficient
```

### Configuration Optimization

```cpp
// Reduce buffer sizes if memory constrained
#define SENSOR_DATA_BUFFER_SIZE 50    // From 100
#define ALERT_QUEUE_SIZE        16    // From 32

// Reduce task stack sizes carefully
#define TASK_STACK_SENSOR       1536   // From 2048

// Increase sampling intervals if not needed
#define SENSOR_SAMPLING_RATE_MS 1000   // From 500
```

## Continuous Integration

### CI/CD Configuration (GitHub Actions)

Create `.github/workflows/build.yml`:

```yaml
name: Build & Test

on: [push, pull_request]

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v2
      
      - name: Install dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y cmake build-essential
          
      - name: Build
        run: |
          mkdir build && cd build
          cmake ..
          cmake --build .
          
      - name: Test
        run: |
          cd build
          ctest --output-on-failure
```

## Distribution

### Creating Release Package

```bash
# Clone clean repository
git clone https://github.com/yourrepo/ims-release.git
cd ims-release

# Build
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build .

# Package
mkdir ims-v1.0.0-release
cp ../README.md ims-v1.0.0-release/
cp ../firmware/ ims-v1.0.0-release/
cp ../docs/ ims-v1.0.0-release/

# Compress
tar -czf ims-v1.0.0-release.tar.gz ims-v1.0.0-release/
zip -r ims-v1.0.0-release.zip ims-v1.0.0-release/
```

---

**Author**: Mohamed Moncef Amor  
**Last Updated**: April 2, 2026
