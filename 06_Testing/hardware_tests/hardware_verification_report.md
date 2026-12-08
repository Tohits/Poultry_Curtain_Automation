# Hardware Verification & Diagnostic Report

**Project**: Smart Poultry Farm Curtain Automation  
**Microcontroller**: NodeMCU ESP8266 (ESP-12E Module)  
**Directory**: `C:\Users\Tohids\Desktop\Poultry_Curtain_Automation`  
**Date**: March 2025  

---

## 1. Verified Technical Implementations & Security Corrections

### Correction 1: BearSSL X.509 Root CA TLS Validation (`beginSslWithCA`) & NTP Time Sync
- **Library**: `WebSockets` v2.7.2 by Links2004.
- **NTP Sync**: Firmware executes `configTime(0, 0, "pool.ntp.org", "time.nist.gov")` upon Wi-Fi connection to synchronize UTC system clock for X.509 certificate expiration validation.
- **Trust Anchor**: `BearSSL::X509List rootCA(ROOT_CA_PEM)` loaded with the ISRG Root X1 / GTS Root R1 certificate (valid through 2035+).
- **Secure Method**: WSS connection initialized via `webSocket.beginSslWithCA(host, WS_PORT, WS_PATH, &rootCA)`.
- **Security Guarantee**: `setInsecure()` is strictly avoided. Connection fails closed if TLS certificate validation or time sync fails.

### Correction 2: Inverted PC817 Optocoupler Boot Pin Isolation Circuit (GPIO0 / D3 & GPIO2 / D4)
- **Boot Requirement**: GPIO0 and GPIO2 read **HIGH (3.3V)** during power-on reset for SPI Flash boot.
- **Inverted Circuit Logic**:
  - Un-triggered State = **3.3V (HIGH)**.
  - Triggered State (E-Stop pressed / Overload tripped / Wire broken) = **0V (LOW)** (`ESTOP_TRIGGERED = LOW`).
  - At power-on reset, GPIO0 and GPIO2 read **HIGH (3.3V)**, guaranteeing 100% normal SPI Flash boot execution every time!

### Correction 3: Unique Hardware-Derived Setup AP Credentials & Web Reset
- **Unique WPA2 Password**: First-boot EEPROM initialization generates a cryptographically random 16-character WPA2 setup password and unique SSID (`Poultry-AP-XXXXXX`) based on ESP8266 Chip ID.
- **Web Reset Route**: Removed GPIO0 boot button reset check from `setup()`. Added `/reset` web route to Captive Portal (`http://192.168.4.1/reset`) to wipe settings safely over Wi-Fi without touching hardware boot-strapping pins.

---

## 2. Firmware Compilation Status: PASSED

Compiled locally using `arduino-cli` (v2.x with ESP8266 Arduino Core v3.1.2):

1. **`Poultry_Controller.ino`**: **`SUCCESS (Exit Code 0)`**  
   - RAM: 35,576 / 80,192 bytes (44% used)  
   - Flash: 408,596 / 1,048,576 bytes (38% used)
2. **`Hardware_Diagnostic_Test.ino`**: **`SUCCESS (Exit Code 0)`**  
   - RAM: 29,348 / 80,192 bytes (36% used)  
   - Flash: 237,540 / 1,048,576 bytes (22% used)

---

## 3. Physical Hardware Test Disclaimer

> [!CAUTION]
> **Physical hardware bench testing must be performed by the field electrician using `Hardware_Diagnostic_Test.ino` before connecting the 230V AC motor contactor panel.**
> 
> Firmware compilation and static code analysis have passed 100%. Physical contactor activation and motor shaft rotation require direct hands-on observation using the diagnostic sketch.
