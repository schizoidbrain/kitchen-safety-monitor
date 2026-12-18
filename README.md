# IoT-Based Kitchen Safety Monitoring System

A low-cost, real-time kitchen safety monitor built on the **ESP32**. It detects gas/smoke leaks, carbon monoxide (CO), and abnormal temperature rise, then alerts you instantly with LEDs, a buzzer, and **Telegram** messages on your phone. If the internet goes down, the local alarms keep working.

![Platform](https://img.shields.io/badge/platform-ESP32-blue)
![Framework](https://img.shields.io/badge/framework-Arduino-00979D)
![Build](https://img.shields.io/badge/build-PlatformIO-orange)
![Cost](https://img.shields.io/badge/total%20cost-%E2%89%A41060%20BDT-green)

<p align="center">
  <img src="docs/hardware.jpg" alt="Working hardware prototype on a breadboard" width="600">
</p>

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Hardware](#hardware)
- [Pin Mapping](#pin-mapping)
- [Circuit Diagram](#circuit-diagram)
- [Software & Libraries](#software--libraries)
- [Getting Started](#getting-started)
- [Project Structure](#project-structure)
- [How It Works](#how-it-works)
- [Alarm Logic](#alarm-logic)
- [Testing Results](#testing-results)
- [Cost Breakdown](#cost-breakdown)
- [Known Limitations](#known-limitations)
- [Future Work](#future-work)
- [Safety Disclaimer](#safety-disclaimer)
- [References](#references)

---

## Overview

Kitchen accidents such as gas leaks, CO poisoning, and fires are a serious threat to life and property. Commercial safety systems exist, but they are often expensive and complex to install, especially in developing countries.

This project is a working prototype that is **affordable, easy to install, and expandable**. The ESP32 reads three sensors, drives local visual and audio alarms, and sends detailed warnings through the Telegram Bot API.

## Features

- 🔥 **Gas & smoke detection** with an MQ-2 sensor (LPG, methane, smoke)
- ☁️ **Carbon monoxide detection** with an MQ-7 sensor
- 🌡️ **Temperature & humidity monitoring** with a DHT11 sensor
- 📱 **Instant Telegram alerts** with sensor type, current value, and threshold
- 💡 **Visual indicators**: red LED for gas/CO, blue LED for high temperature
- 🔊 **Audio alarm**: buzzer with a non-blocking beep pattern
- 📶 **Offline mode**: if WiFi is unavailable (20 s timeout), local alarms still work
- ⚠️ **Multi-hazard summary**: an extra message when more than one alarm is active
- 🖥️ **Serial monitor logging** at 115200 baud for debugging

## Hardware

| Component | Qty | Purpose |
|---|---|---|
| ESP32 dev board | 1 | Main controller with built-in WiFi |
| MQ-2 sensor | 1 | Gas / smoke detection |
| MQ-7 sensor | 1 | Carbon monoxide detection |
| DHT11 | 1 | Temperature & humidity |
| Active buzzer | 1 | Audio alarm |
| LEDs (red, blue) | 2 | Visual alarm indicators |
| Breadboard | 2 | Solderless prototyping |
| Jumper wires | 20 | Connections |
| Micro USB cable | 1 | Power and code upload |

**Power:** the ESP32 is powered over micro USB. The `VIN` pin supplies 5 V to the MQ-2 and MQ-7; the DHT11 and other components use 3.3 V.

## Pin Mapping

| Device | ESP32 GPIO | Notes |
|---|---|---|
| MQ-2 (analog out) | **34** | Powered from 5 V (VIN) |
| MQ-7 (analog out) | **33** | Powered from 5 V (VIN) |
| DHT11 (data) | **4** | Powered from 3.3 V |
| Buzzer | **19** | Active buzzer |
| Red LED | **22** | Gas / CO indicator |
| Blue LED | **18** | High-temperature indicator |

> Use a series resistor (around 220 Ω) with each LED.

## Circuit Diagram

<p align="center">
  <img src="docs/circuit-diagram.jpg" alt="Circuit diagram" width="700">
</p>

## Software & Libraries

- **[PlatformIO](https://platformio.org/)** (VS Code extension) for building and uploading
- **Arduino framework** for ESP32
- **WiFi.h** and **HTTPClient.h** (included with the ESP32 Arduino core)
- **[Adafruit DHT sensor library](https://github.com/adafruit/DHT-sensor-library)** for the DHT11
- **[Telegram Bot API](https://core.telegram.org/bots/api)** for alerts (HTTP POST to `sendMessage`)

## Getting Started

### 1. Clone the repository

```bash
git clone https://github.com/<your-username>/<your-repo-name>.git
cd <your-repo-name>
```

### 2. Wire the circuit

Connect everything as shown in the [pin mapping](#pin-mapping) and [circuit diagram](#circuit-diagram).

### 3. Create a Telegram bot

1. Open Telegram and chat with **[@BotFather](https://t.me/BotFather)**.
2. Send `/newbot` and follow the steps. Copy the **bot token**.
3. Send any message to your new bot.
4. Open `https://api.telegram.org/bot<YOUR_TOKEN>/getUpdates` in a browser and find your **chat ID** (`"chat":{"id": ...}`).

### 4. Add your credentials

Copy `include/secrets.example.h` to `src/secrets.h` (do **not** commit it; it is already in `.gitignore`) and fill in your values:

```cpp
#define WIFI_SSID  "your-wifi-name"
#define WIFI_PASS  "your-wifi-password"
#define BOT_TOKEN  "123456:ABC-your-bot-token"
#define CHAT_ID    "your-chat-id"
```

> ⚠️ Never push your real WiFi password or bot token to GitHub. If you leak a bot token, revoke it with `/revoke` in BotFather.

### 5. PlatformIO configuration

`platformio.ini`:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    adafruit/DHT sensor library
    adafruit/Adafruit Unified Sensor
```

### 6. Build, upload, and monitor

```bash
pio run --target upload
pio device monitor
```

Once connected to WiFi, you should receive a "Kitchen Alarm ONLINE" message on Telegram.

> **Sensor warm-up:** MQ-series sensors need a few minutes to warm up before readings stabilise. A new sensor benefits from a longer initial burn-in.

## Project Structure

```
kitchen-safety-monitor/
├── src/
│   ├── main.cpp                # firmware
│   └── secrets.h               # your credentials (gitignored)
├── include/
│   └── secrets.example.h       # credentials template
├── docs/
│   ├── circuit-diagram.jpg
│   ├── simulation.jpg
│   ├── hardware.jpg
│   └── project-report.pdf      # full project report
├── platformio.ini
├── .gitignore
├── LICENSE
└── README.md
```

## How It Works

1. On boot, the ESP32 initialises the pins and DHT11, then tries to connect to WiFi (20 s timeout).
2. If WiFi connects, a startup message is sent to Telegram. If not, the system runs in **offline mode**.
3. In the main loop it reads the MQ-2 and MQ-7 analog values and the DHT11 temperature (at most every 3 s).
4. Readings are compared against thresholds, and the LEDs, buzzer, and Telegram alerts are updated.
5. Everything is logged to the serial monitor.

## Alarm Logic

| Hazard | Threshold | Red LED | Blue LED | Buzzer | Telegram |
|---|---|:---:|:---:|:---:|:---:|
| Gas / smoke (MQ-2) | `> 1000` (ADC value) | ✅ | | ✅ | ✅ |
| Carbon monoxide (MQ-7) | `> 1000` (ADC value) | ✅ | | ✅ | ✅ |
| High temperature (DHT11) | `> 40 °C` | | ✅ | ✅ | ✅ |
| Multiple hazards | any two or more | ✅ | ✅ | ✅ | Summary message |
| Normal | none | | | | |

Key settings (in the source):

```cpp
#define MQ2_THRESHOLD         1000
#define MQ7_THRESHOLD         1000
#define TEMP_THRESHOLD        40.0
#define WIFI_TIMEOUT_MS       20000
#define TELEGRAM_COOLDOWN_MS  5000
#define BUZZER_ON_MS          200
#define BUZZER_OFF_MS         2000
```

The ESP32 ADC is 12-bit (0 to 4095), so a threshold of 1000 is roughly a quarter of the full range. Tune it for your sensors and environment.

## Testing Results

Typical readings in normal conditions: MQ-2 around 200 to 500, MQ-7 around 100 to 300, temperature around 25 to 30 °C.

<p align="center">
  <img src="docs/simulation.jpg" alt="Simulation with all alarms triggered" width="650">
  <br><em>Simulation: gas and temperature alarms active (red and blue LEDs lit)</em>
</p>

| Test scenario | Expected result | Result |
|---|---|:---:|
| Lighter near MQ-2 | Red LED + buzzer + Telegram | ✅ Passed |
| Lighter near MQ-7 | Red LED + buzzer + Telegram | ✅ Passed |
| Warm air on DHT11 (> 40 °C) | Blue LED + buzzer + Telegram | ✅ Passed |
| Normal condition | All LEDs and buzzer off | ✅ Passed |
| WiFi disconnected | Offline mode, local alarms work | ✅ Passed |
| Multiple simultaneous alarms | LEDs + summary Telegram | ✅ Passed |

## Cost Breakdown

| Component | Qty | Cost (BDT) |
|---|:---:|---:|
| ESP32 dev board | 1 | 380 |
| MQ-2 sensor | 1 | 120 |
| MQ-7 sensor | 1 | 150 |
| DHT11 | 1 | 100 |
| Buzzer | 1 | 5 |
| LED | 2 | 5 |
| Jumper wires | 20 | 100 |
| Breadboard | 2 | 200 |
| **Total** | | **1060** |

## Known Limitations

- **Prototype only.** Thresholds are raw ADC values and are not calibrated to ppm.
- **MQ-7 heating cycle:** the MQ-7 is designed for alternating high/low heater voltage; running it at constant 5 V gives only approximate CO readings.
- **ADC voltage:** MQ module analog outputs can exceed 3.3 V when powered from 5 V. Use a voltage divider on the signal lines to protect the ESP32 ADC pins.
- **Telegram messages** are sent as a form-encoded POST without URL-encoding, and a 5 s cooldown may suppress a second message sent right after the first.
- **No WiFi reconnect:** if the initial connection times out, the system stays in offline mode until reboot.
- **No "all clear" message** is sent to Telegram when conditions return to normal.

## Future Work

- Automatic exhaust fan control via relay
- Cloud data logging and a live dashboard
- Integration with home automation platforms (Home Assistant, etc.)
- WiFi auto-reconnect and an "all clear" notification
- Proper sensor calibration (ppm) and MQ-7 heater cycling
- Non-blocking main loop for more precise buzzer timing
- Custom PCB and enclosure

## Safety Disclaimer

This is an educational prototype. It is **not** a certified safety device and must not be relied on as the only protection against gas leaks, CO poisoning, or fire. Always use certified detectors in real homes.

## References

1. Espressif Systems, [ESP32 Datasheet](https://www.espressif.com/en/products/socs/esp32)
2. [Telegram Bot API Documentation, "Sending Messages"](https://core.telegram.org/bots/api)
3. [Arduino ESP32 Core](https://github.com/espressif/arduino-esp32)

## License

Released under the [MIT License](LICENSE). Add a `LICENSE` file to your repository, or change this to your preferred license.
