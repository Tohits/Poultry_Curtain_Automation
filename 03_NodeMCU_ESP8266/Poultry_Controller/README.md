# NodeMCU ESP8266 Firmware Setup, TLS & Boot Safety Manual

## 1. Required Libraries & Version Matrix

Install these libraries via Arduino IDE Library Manager (`Ctrl+Shift+I`):

| Library Name | Author | Version | Purpose / Required Header |
| :--- | :--- | :--- | :--- |
| **WebSockets** | Markus Sattler (Links2004) | `2.7.2` | `#include <WebSocketsClient.h>` (BearSSL TLS WSS Gateway) |
| **ArduinoJson** | Benoit Blanchon | `7.4.3` | `#include <ArduinoJson.h>` (JSON Serialization) |
| **ESP8266WiFi** | ESP8266 Community | `1.0.0` (Built-in) | `#include <ESP8266WiFi.h>` (Station mode networking) |
| **DNSServer** | ESP8266 Community | `1.1.1` (Built-in) | `#include <DNSServer.h>` (Captive Portal DNS) |
| **ESP8266WebServer** | ESP8266 Community | `1.0.0` (Built-in) | `#include <ESP8266WebServer.h>` (Captive Portal Web UI) |
| **EEPROM** | ESP8266 Community | `1.0.0` (Built-in) | `#include <EEPROM.h>` (Flash Credential Storage) |

---

## 2. BearSSL TLS Certificate Validation Method (`wss://`)

- **Root CA Validation (Default)**:
  By default, when `DEFAULT_RENDER_SSL_FINGERPRINT` is left as default zeroes, the ESP8266 BearSSL engine performs standard **X.509 Root CA Trust Anchor Certificate Validation** via `WiFiClientSecure`. This validates TLS certificates issued by Google Trust Services / Let's Encrypt (valid through 2035+) without breaking when Render renews SSL certificates every 90 days.
- **Optional Fingerprint Pinning**:
  If certificate fingerprint pinning is desired, enter the current 20-byte SHA-1 fingerprint into the Captive Portal setup form (`http://192.168.4.1`).

> **Security Guarantee**: `setInsecure()` is strictly avoided in production code.

---

## 3. PC817 Optocoupler Boot Pin Isolation (GPIO0 / D3 & GPIO2 / D4)

- **Boot Requirement**: ESP8266 GPIO0 (D3) and GPIO2 (D4) MUST be **HIGH (3.3V)** during power-on reset for SPI Flash boot.
- **PC817 Optocoupler Circuit**:
  - Connect a 10kΩ pull-up resistor from 3.3V to the PC817 collector output connected to NodeMCU GPIO0/GPIO2.
  - During startup/reset, the phototransistor is OFF, holding GPIO0 and GPIO2 **HIGH (3.3V)**, guaranteeing normal boot execution.
  - Wire disconnections or open switch contacts release the optocoupler and drive input **HIGH**, triggering an instant fail-safe shutdown.

---

## 4. 📶 Wi-Fi Captive Portal User Manual (`http://192.168.4.1`)

1. **Power On**: On first boot, the NodeMCU creates a unique Access Point:
   - **Wi-Fi Name**: `Poultry-AP-XXXXXX` (Unique MAC Chip ID suffix)
   - **Password**: `Poultry_XXXXXX` (Unique MAC Chip ID password logged to Serial)
2. **Connect**: Connect your smartphone to the Access Point.
3. **Configure**: Open `http://192.168.4.1` in your mobile browser.
4. **Save**: Select your farm Wi-Fi SSID, enter password, WSS domain (`poultry-curtain-automation.onrender.com`), and Device JWT Token. Click **Save & Connect Network**.
