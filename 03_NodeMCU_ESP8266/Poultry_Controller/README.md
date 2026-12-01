# NodeMCU ESP8266 Firmware Setup & Captive Portal Instructions

## Hardware & Environment Overview
- **Microcontroller**: NodeMCU ESP8266 (ESP-12E / ESP-12F Mod Module)
- **Framework**: ESP8266 Arduino Core (v3.1.2 or higher)
- **Features**: Built-in Wi-Fi Captive Portal (192.168.4.1), EEPROM Credential Storage, 2 Single-Channel Relays.

---

## 📶 Wi-Fi Captive Portal User Guide

No need to hardcode Wi-Fi credentials!

1. **Power On**: On first boot (or if saved Wi-Fi is out of range), the NodeMCU starts an Access Point named:
   - **Wi-Fi Name (SSID)**: `Poultry-Curtain-AP`
   - **Password**: `12345678`
2. **Connect**: Connect your smartphone, tablet, or laptop to `Poultry-Curtain-AP`.
3. **Open Portal**: A captive portal web page will open automatically (or navigate to `http://192.168.4.1` in your browser).
4. **Scan & Select**:
   - Select your farm's Wi-Fi network from the dropdown list.
   - Enter your Wi-Fi password.
   - Enter your Render WebSocket domain (e.g. `poultry-backend.onrender.com`).
   - Enter your Device JWT Token.
5. **Save**: Click **Save & Connect**. The NodeMCU will save settings to internal EEPROM, reboot, and connect to your farm network automatically!

---

## Required Arduino IDE Libraries

1. **WebSockets** by *Links2004* (Markus Sattler) - Version `2.4.1` or higher
2. **ArduinoJson** by *Benoit Blanchon* - Version `6.21.x` or `7.x`
3. **ESP8266WiFi**, **DNSServer**, **ESP8266WebServer**, **EEPROM** (Bundled with ESP8266 Board Package)

---

## Arduino IDE Board Configuration

| Setting | Selection |
| :--- | :--- |
| **Board** | `NodeMCU 1.0 (ESP-12E Module)` |
| **Upload Speed** | `921600` |
| **CPU Frequency** | `80 MHz` |
| **Flash Size** | `4MB (FS:1MB OTA:~1019KB)` |
| **Port** | Select your NodeMCU COM port |
