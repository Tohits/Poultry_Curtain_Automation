# NodeMCU ESP8266 Firmware Setup & Flashing Instructions

## Hardware & Environment Overview
- **Microcontroller**: NodeMCU ESP8266 (ESP-12E / ESP-12F Mod Module)
- **Framework**: ESP8266 Arduino Core (v3.1.2 or higher)
- **IDE**: Arduino IDE 2.x / 1.8.x or PlatformIO

---

## Required Arduino IDE Libraries

Install the following libraries via the Arduino Library Manager (`Ctrl+Shift+I`):

1. **WebSockets** by *Links2004* (Markus Sattler) - Version `2.4.1` or higher
   - Note: Provides `WebSocketsClient.h` with BearSSL support for Secure WSS.
2. **ArduinoJson** by *Benoit Blanchon* - Version `6.21.x` or `7.x`
3. **ESP8266WiFi** (Bundled with ESP8266 Arduino Board Package)

---

## Arduino IDE Board Configuration Settings

Go to **Tools** menu in Arduino IDE and configure:

| Setting | Selection |
| :--- | :--- |
| **Board** | `NodeMCU 1.0 (ESP-12E Module)` |
| **Upload Speed** | `921600` (or `115200` if cable fails) |
| **CPU Frequency** | `80 MHz` (or `160 MHz` for heavier TLS processing) |
| **Flash Size** | `4MB (FS:1MB OTA:~1019KB)` |
| **lwIP Variant** | `v2 Lower Memory` |
| **SSL Support** | `All SSL ciphers ( BearSSL )` |
| **Port** | Select your NodeMCU COM port (e.g., `COM3`, `/dev/ttyUSB0`) |

---

## Pre-Upload Configuration Steps

Before uploading `Poultry_Controller.ino`:
1. Open `config.h`.
2. Set your Wi-Fi SSID (`WIFI_SSID`) and password (`WIFI_PASSWORD`).
3. Set your Render Backend URL (`WS_HOST`), e.g., `poultry-backend.onrender.com`.
4. Enter your pre-generated device JWT token in `DEVICE_JWT_TOKEN`.
5. Verify the relay active polarity (`RELAY_ACTIVE_LOW` true/false) matches your relay board.

---

## Flashing the Device
1. Connect the NodeMCU ESP8266 via Micro-USB to your computer.
2. Click **Verify** (Checkmark) to verify compilation.
3. Click **Upload** (Right Arrow) to flash the firmware.
4. Open **Serial Monitor** at `115200 baud` to view boot status and WebSocket connection logs.
