# Power-Managed DHT22 Sensor System

**Power Management & Deep Sleep**

A battery-efficient ESP32 temperature and humidity monitoring system using deep sleep to extend battery life by 50-100x compared to continuous operation.

---

## 📋 Table of Contents

- [Overview](#🎯-overview)
- [Features](#features)
- [Hardware Requirements](#hardware-requirements)
- [Wiring Diagram](#wiring-diagram)
- [Project Structure](#project-structure)
- [Software Architecture](#software-architecture)
- [Installation & Setup](#installation--setup)
- [Configuration](#configuration)
- [Usage](#usage)
- [Power Consumption](#power-consumption)
- [Troubleshooting](#troubleshooting)

---

## 🎯 Overview

This project demonstrates advanced power management techniques on ESP32 by implementing a DHT22 temperature/humidity sensor that:

- Reads sensor data at configurable intervals (default: 30 seconds for testing, 600 seconds for production)
- Enters deep sleep between readings to minimize power consumption
- Persists data across sleep cycles using RTC memory
- Provides visual feedback via LED status indicators
- Implements retry logic for reliable sensor readings after wake-up

**Key Achievement:** Extends battery life from ~10 hours (continuous operation) to **2+ days** (30-second intervals) or **weeks** (10-minute intervals) on the same 2000mAh battery.

---

## ✨ Features

### Core Functionality

- **Deep Sleep Management**: ESP32 enters deep sleep between sensor readings, consuming only 10-150µA
- **Timer-Based Wake-Up**: Automatically wakes at configurable intervals
- **RTC Memory Persistence**: Boot count and last sensor readings survive deep sleep
- **Sensor Reading with Retry Logic**: Up to 3 attempts with 2-second delays for reliability
- **GPIO Reinitialization**: Proper GPIO configuration after deep sleep wake-up
- **LED Status Indicators**:
  - 2 blinks on wake-up
  - 3 blinks before entering sleep

### Power Optimization

- Open-drain GPIO mode for DHT22 communication
- Stabilization delay after wake-up
- Minimal active time (~5 seconds per cycle)
- Deep sleep between readings

---

## 🔧 Hardware Requirements

### Components

- **ESP32 Development Board** (ESP32-DevKitC or similar)
- **DHT22 Sensor** (AM2302) - Temperature and humidity sensor
- **LED** (built-in on GPIO 2)
- **Breadboard** (for prototyping)
- **Jumper Wires** (Male-to-Female for DHT22 connection)
- **USB Cable** (for programming and power)

### Optional

- **Battery** (18650 Li-Ion or similar, 2000mAh+)
- **TP4056 Charging Module** (for battery operation)
- **Multimeter** (for power consumption measurement)

---

## 🔌 Wiring Diagram

### DHT22 to ESP32 Connections

```
ESP32               DHT22 Sensor
-----               ------------
3.3V    ────────►   + (VCC)
GPIO 4  ────────►   out (DATA)
GND     ────────►   - (GND)

LED (built-in)
GPIO 2  ────────►   LED (on-board)
```

### Pin Configuration

| Component | ESP32 Pin | Notes |
|-----------|-----------|-------|
| DHT22 VCC | 3.3V | Can also use 5V if needed |
| DHT22 DATA | GPIO 4 | Configurable in code |
| DHT22 GND | GND | Common ground |
| LED | GPIO 2 | Built-in LED on most ESP32 boards |

**Note:** DHT22 module typically has built-in pull-up resistor. External 10kΩ pull-up not required.

---

## 📁 Project Structure

```
power_managed_sensor/
├── components/
│   └── dht22/
│       ├── include/
│       │   └── dht22.h          # DHT22 driver API
│       ├── dht22.c              # DHT22 implementation with GPIO init
│       └── CMakeLists.txt       # Component build config
├── main/
│   ├── main.c                   # Main application logic
│   └── CMakeLists.txt           # Main component config
├── CMakeLists.txt               # Project root config
└── README.md                    # This file
```

---

## 🏗️ Software Architecture

### System Flow

```
┌─────────────┐
│   Power-On  │
│  or Wake-Up │
└──────┬──────┘
       │
       ▼
┌─────────────────┐
│ Increment Boot  │
│ Count (RTC Mem) │
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│ Initialize LED  │
│ Blink 2x (Awake)│
└──────┬──────────┘
       │
       ▼
┌─────────────────────┐
│ Wait 2s for Sensor  │
│   Stabilization     │
└──────┬──────────────┘
       │
       ▼
┌─────────────────────┐
│  Read DHT22 Sensor  │
│  (Retry up to 3x)   │
└──────┬──────────────┘
       │
       ├─Success──► Store in RTC Memory
       │
       └─Failure──► Keep Last Values
       │
       ▼
┌─────────────────────┐
│  Display Summary    │
│ (Boot #, Temp, Hum) │
└──────┬──────────────┘
       │
       ▼
┌─────────────────────┐
│ Blink LED 3x        │
│ (Going to Sleep)    │
└──────┬──────────────┘
       │
       ▼
┌─────────────────────┐
│   Deep Sleep for    │
│   N seconds         │
└──────┬──────────────┘
       │
       └──► Wake-Up (Timer) ──► Loop back to top
```

### Key Components

**1. RTC Memory Variables**

```c
RTC_DATA_ATTR int boot_count = 0;
RTC_DATA_ATTR float last_temperature = 0.0;
RTC_DATA_ATTR float last_humidity = 0.0;
```

These variables persist across deep sleep cycles.

**2. DHT22 Driver**

- Reinitializes GPIO after deep sleep
- Open-drain mode with pull-up enabled
- Implements 1-wire protocol for DHT22 communication

**3. Retry Logic**

- Up to 3 read attempts
- 2-second delay between attempts
- Handles timing-critical sensor stabilization

**4. Deep Sleep Configuration**

```c
esp_sleep_enable_timer_wakeup(SLEEP_DURATION_SEC * 1000000ULL);
esp_deep_sleep_start();
```

---

## 🚀 Installation & Setup

### Prerequisites

1. **ESP-IDF v5.x** installed and configured
2. **USB driver** for ESP32 (CP2102/CH340)
3. **VSCode with ESP-IDF extension** (recommended) or command line

### Build and Flash

```bash
# Navigate to project directory
cd /Users/kennedyowusu/Codes/iot/power_managed_sensor

# Set target (first time only)
idf.py set-target esp32

# Build the project
idf.py build

# Flash to ESP32 and monitor serial output
idf.py -p /dev/tty.SLAB_USBtoUART flash monitor

# To exit monitor: Ctrl+]
```

---

## ⚙️ Configuration

### Adjusting Sleep Duration

Edit `main/main.c`:

```c
// For testing (30 seconds)
#define SLEEP_DURATION_SEC 30

// For production (10 minutes)
#define SLEEP_DURATION_SEC 600

// For long-term monitoring (1 hour)
#define SLEEP_DURATION_SEC 3600
```

### Changing GPIO Pins

**DHT22 Data Pin:**

```c
// In main/main.c
#define DHT22_PIN GPIO_NUM_4  // Change to your preferred GPIO
```

**LED Pin:**

```c
// In main/main.c
#define LED_PIN GPIO_NUM_2  // Change if using external LED
```

### Adjusting Retry Attempts

```c
// In read_sensor() function, main/main.c
for (int attempt = 1; attempt <= 3; attempt++) {  // Change 3 to desired attempts
    // ... retry logic
}
```

---

## 📊 Usage

### Serial Monitor Output

**First Boot (Power-On):**

```
=================================
Power-Managed Sensor - Boot #1
=================================
Wake-up cause: Power-on reset
Waiting for sensor to stabilize...
Reading DHT22 (attempt 1/3)...
✓ Success: Temperature: 28.3°C, Humidity: 77.2%
=== Boot Summary ===
Boot count: 1
Current reading: 28.3°C, 77.2%
==================
Entering deep sleep for 30 seconds...
```

**Subsequent Wake-Ups:**

```
=================================
Power-Managed Sensor - Boot #2
=================================
Wake-up cause: Timer
Waiting for sensor to stabilize...
Reading DHT22 (attempt 1/3)...
✓ Success: Temperature: 28.1°C, Humidity: 77.9%
=== Boot Summary ===
Boot count: 2
Current reading: 28.1°C, 77.9%
==================
Entering deep sleep for 30 seconds...
```

### LED Behavior

- **2 quick blinks**: System just woke up, reading sensor
- **3 quick blinks**: About to enter deep sleep
- **No blinking**: System is in deep sleep (consuming minimal power)

### Expected Behavior

1. System boots and increments boot counter
2. LED blinks twice (awake)
3. Waits 2 seconds for sensor stabilization
4. Attempts to read DHT22 (up to 3 tries)
5. Displays readings and boot count
6. LED blinks three times (going to sleep)
7. Enters deep sleep for configured duration
8. Wakes up and repeats from step 1

---

## ⚡ Power Consumption

### Measured Current Draw

| State | Current | Duration | Notes |
|-------|---------|----------|-------|
| **Active (Reading)** | ~200mA | 5 seconds | CPU running, sensor reading |
| **Deep Sleep** | 10-150µA | Variable | Only RTC active |

### Battery Life Calculations

**Scenario 1: 30-Second Intervals (Testing)**

- Active: 200mA × 5s = 0.28mAh
- Sleep: 0.01mA × 25s = 0.007mAh
- Per cycle: ~0.29mAh
- Cycles per hour: 120
- Hourly consumption: ~35mAh
- **2000mAh battery: ~57 hours (2.4 days)**

**Scenario 2: 10-Minute Intervals (Production)**

- Active: 200mA × 5s = 0.28mAh
- Sleep: 0.01mA × 595s = 0.17mAh
- Per cycle: ~0.45mAh
- Cycles per hour: 6
- Hourly consumption: ~2.7mAh
- **2000mAh battery: ~740 hours (31 days!)**

**Compare to Continuous Operation:**

- 200mA continuous = 2000mAh / 200mA = **10 hours**

**Improvement: 50-100x longer battery life!**

---

## 🔧 Troubleshooting

### Issue: DHT22 Response Timeout

**Symptoms:**

```
E (2716) DHT22: No response from sensor (timeout waiting for LOW)
```

**Solutions:**

1. **Check wiring** - Verify all connections are secure
2. **Verify power** - DHT22 should have stable 3.3V or 5V
3. **Wait longer** - Increase stabilization delay in main.c:

   ```c
   vTaskDelay(pdMS_TO_TICKS(3000));  // Increase from 2000 to 3000ms
   ```

4. **Check sensor** - Test with original non-sleep project to verify sensor works
5. **Try different GPIO** - Some GPIO pins work better than others

### Issue: Readings Always 0.0°C, 0.0%

**Cause:** Sensor not connected or failing all retry attempts

**Solutions:**

1. **Double-check connections** - Make sure DHT22 is actually plugged in!
2. **Verify GPIO pin** - Ensure code matches physical wiring
3. **Test sensor separately** - Use basic DHT22 example to verify sensor works

### Issue: Boot Count Not Incrementing

**Cause:** Not using proper deep sleep or RTC memory

**Solutions:**

1. **Verify deep sleep is called** - Check serial output shows "Entering deep sleep"
2. **Check RTC_DATA_ATTR** - Variables must have this attribute to persist
3. **Don't use regular reset** - Use deep sleep wake-up, not manual reset button

### Issue: High Power Consumption in Sleep

**Possible Causes:**

- WiFi/Bluetooth not disabled (we don't use them, so they shouldn't be on)
- Peripheral not powered down
- External components drawing current

**Debug Steps:**

1. Measure actual current with multimeter
2. Check ESP32 datasheet for expected deep sleep current
3. Ensure all unused peripherals are disabled

### Issue: LED Not Blinking

**Solutions:**

1. **Check LED_PIN definition** - Make sure it matches your board
2. **Try external LED** - Built-in LED may not exist on all boards
3. **Verify GPIO initialization** - led_init() should be called

---

## 🎓 Week 10 Learning Outcomes

### Concepts Mastered

1. **Deep Sleep Modes**
   - ESP32 sleep states (active, modem sleep, light sleep, deep sleep)
   - Timer-based wake-up configuration
   - Sleep power consumption characteristics

2. **RTC Memory**
   - Using `RTC_DATA_ATTR` for persistent variables
   - Data that survives deep sleep
   - Boot count tracking across cycles

3. **GPIO Management After Sleep**
   - GPIO reinitialization after deep sleep wake-up
   - Open-drain vs push-pull modes
   - Pull-up/pull-down configuration

4. **Sensor Timing & Reliability**
   - Stabilization delays after power-on
   - Retry logic for unreliable sensors
   - DHT22 1-wire protocol timing requirements

5. **Power Optimization Strategies**
   - Minimizing active time
   - Deep sleep as default state
   - Wake → Read → Sleep cycle pattern

6. **Hardware Debugging**
   - Systematic troubleshooting approach
   - **Always check physical connections first!**
   - Using LED indicators for status feedback

### Skills Developed

- Power consumption calculation and optimization
- Real-time operating system (RTOS) sleep management
- Hardware interfacing with timing-critical protocols
- System state persistence across resets
- Battery-powered embedded system design

### Mistakes & Lessons

1. **The Unplugged Sensor Incident**: Spent significant time debugging perfect code because DHT22 wasn't connected. **Lesson: Hardware first, code second!**

2. **GPIO Reinitialization**: Learned that GPIO pins must be explicitly reconfigured after deep sleep wake-up.

3. **Sensor Stabilization**: Discovered DHT22 needs 2+ seconds to stabilize after ESP32 wake-up.

---

### Future Enhancements

**Add GPIO Wake-Up (Button)**

```c
// Wake on button press (EXT0 wake source)
esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);  // Wake when GPIO 0 goes LOW
```

**Add Data Logging**

- Store multiple readings in RTC memory
- Average readings over time
- Detect trends (temperature rising/falling)

**Network Integration (Week 13+)**

- Wake up periodically
- Connect to WiFi
- Send data to cloud (MQTT/HTTP)
- Return to deep sleep

**Conditional Sleep**

```c
// Stay awake if temperature > threshold
if (temperature > 30.0) {
    vTaskDelay(pdMS_TO_TICKS(10000));  // Check again in 10s
} else {
    enter_deep_sleep();  // Normal sleep cycle
}
```

---

## 📚 References

- [ESP32 Deep Sleep Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/sleep_modes.html)
- [DHT22 Datasheet](https://www.sparkfun.com/datasheets/Sensors/Temperature/DHT22.pdf)
- [ESP-IDF Power Management](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/power_management.html)
- [RTC Memory in ESP32](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/deep-sleep-stub.html)

---

## 🤝 Contributing

This is a learning project from Week 10 of the embedded systems roadmap. Contributions, suggestions, and improvements are welcome!

---

## 📄 License

MIT License - Free to use for learning and projects

---

## 👨‍💻 Author

### Kennedy Owusu

---

*"Always check the f***ing cables first!" - The debugging lesson we all learn eventually* 😂
