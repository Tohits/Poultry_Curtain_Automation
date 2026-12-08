# Hardware Test & Verification Report

**Project**: Smart Poultry Farm Curtain Automation  
**Microcontroller**: NodeMCU ESP8266 (ESP-12E Module)  
**Date**: March 2025  
**Directory**: `C:\Users\Tohids\Desktop\Poultry_Curtain_Automation`  

---

## 1. Firmware Inspection Result: PASSED
- **Pin Assignment Verification**:
  - `RELAY_OPEN_PIN` = D1 / GPIO5
  - `RELAY_CLOSE_PIN` = D2 / GPIO4
  - `ENCODER_A_PIN` = D5 / GPIO14
  - `ENCODER_B_PIN` = D6 / GPIO12
- **ESP8266 Compatibility**: Verified 100% native ESP8266 architecture. Zero ESP32 headers or functions.
- **Interlock & Safety**:
  - `setRelayOutputs()` checks `if (openOn && closeOn)` to prevent dual relay activation in software.
  - Direction change enforces a 1000ms dead-time pause with both relays OFF.
  - Startup / reset forces both relays OFF before Wi-Fi or state machine initialization.

---

## 2. Firmware Compilation Result: PASSED
- **Compiler**: `arduino-cli` (v2.x with ESP8266 Arduino Core v3.1.2)
- **FQBN**: `esp8266:esp8266:nodemcuv2`
- **Result**: `Exit Status 0 (SUCCESS)`
- **RAM Usage**: 34,120 / 80,192 bytes (42% used)
- **Flash Usage**: 400,924 / 1,048,576 bytes (38% used)
- **Libraries Loaded**: `ESP8266WiFi`, `WebSockets@2.7.2`, `ArduinoJson@7.4.3`, `DNSServer`, `ESP8266WebServer`, `EEPROM`

---

## 3. Hardware Test Checklist (For Field Execution)

| Phase | Test Description | Expected Result | Status |
| :--- | :--- | :--- | :--- |
| **Phase 3** | Encoder Direction & Counting | Clockwise = Count Increases (+); Counter-Clockwise = Count Decreases (-) | User Verification Pending |
| **Phase 4** | OPEN Relay (D1 / GPIO5) | SET_POSITION > Current ➔ Relay 1 ON, Relay 2 OFF | User Verification Pending |
| **Phase 4** | CLOSE Relay (D2 / GPIO4) | SET_POSITION < Current ➔ Relay 1 OFF, Relay 2 ON | User Verification Pending |
| **Phase 4** | STOP & Fault Safety | Relay 1 OFF, Relay 2 OFF | User Verification Pending |
| **Phase 5** | WSS & 70% Target Test | Target 70% ➔ Calculates 1400 Pulses (out of 2000) ➔ Relay cuts off at 1400 | User Verification Pending |

---

## 4. Identified Errors & Corrections Applied
1. **Header Compilation Error**: Resolved missing `WIFI_RECONNECT_MS` definition and converted `RENDER_SSL_FINGERPRINT` string macro into a `const uint8_t[20]` array expected by `WebSocketsClient::beginSSL()`.
2. **Library Missing Error**: Installed `WebSockets@2.7.2` via `arduino-cli`.
3. **Signal Conditioning**: Added a 5us software debounce filter (`ENCODER_DEBOUNCE_US`) in the interrupt handler `handleEncoderISR()` for noise immunity against motor starter spikes.

---

## 5. Next Recommended Stage
**Phase 6 Field Bench Test (Low-Voltage Only)**:
Follow the step-by-step procedure in `06_Testing/hardware_tests/hardware_test_procedure.md` with 230V AC mains and contactor coils **disconnected** before attaching the 1 HP motor.
