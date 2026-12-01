# NodeMCU ESP8266 Firmware Dependencies

This directory lists the exact versions and download sources for external Arduino C++ libraries used by the NodeMCU firmware.

## 1. WebSockets by Links2004
- **Library Name**: `WebSockets`
- **Author**: Markus Sattler (Links2004)
- **Repository**: https://github.com/Links2004/arduinoWebSockets
- **Required Header**: `#include <WebSocketsClient.h>`
- **Description**: Lightweight synchronous WebSocket client supporting secure TLS connections (`wss://`) using ESP8266 BearSSL.

## 2. ArduinoJson
- **Library Name**: `ArduinoJson`
- **Author**: Benoit Blanchon
- **Repository**: https://github.com/bblanchon/ArduinoJson
- **Required Header**: `#include <ArduinoJson.h>`
- **Description**: Efficient JSON parsing and serialization library tailored for embedded microcontrollers.

## 3. ESP8266 Core Libraries (Built-in)
- **ESP8266WiFi**: Provides Wi-Fi Station mode networking (`#include <ESP8266WiFi.h>`).
- **WiFiClientSecure**: BearSSL TLS stack provider (`#include <WiFiClientSecure.h>`).
