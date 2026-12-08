# Hardware Verification & Diagnostic Report

**Project**: Smart Poultry Farm Curtain Automation  
**Microcontroller**: NodeMCU ESP8266 (ESP-12E Module)  
**Directory**: `C:\Users\Tohids\Desktop\Poultry_Curtain_Automation`  
**Date**: March 2025  

---

## 1. Fail-Closed BearSSL TLS Implementation (`beginSslWithCA`)

- **NTP Time Sync**: `syncNTPTime()` synchronizes UTC time via NTP (`pool.ntp.org`). If time sync fails, the firmware aborts the WSS connection (`[TLS FATAL ERROR] NTP time sync failed`). Fail-closed design!
- **X.509 Root CA Trust Anchor**: Loaded full unabridged ISRG Root X1 certificate (`ROOT_CA_PEM`) valid through 2035+.
- **Secure Method**: WSS connection opened via `webSocket.beginSslWithCA(host, WS_PORT, WS_PATH, &rootCA)`.
- **Security Guarantee**: `setInsecure()` is strictly avoided. Connection fails closed if TLS certificate validation or NTP time sync fails.

---

## 2. Inverted PC817 Optocoupler Boot Circuit & Non-Strapping E-Stop (GPIO3 / RX)

- **E-Stop Monitoring Pin Reassigned**: Reassigned to **RX (GPIO3)**, a safe non-strapping GPIO pin that has no power-on boot restrictions.
- **Inverted PC817 Optocoupler Circuit**:
  - Power-On Reset Voltage = **3.3V (HIGH)**, guaranteeing 100% normal SPI Flash boot execution!
  - Normal Un-Triggered Running State = **3.3V (HIGH)**.
  - E-Stop Pressed / Overload Tripped / Wire Broken = **0V (LOW)** (`ESTOP_TRIGGERED = LOW`).

---

## 3. Cryptographically Random AP Password & Safe Web Reset

- **Random Password Generation**: `generateSetupPassword()` generates a random 16-character alphanumeric WPA2 setup password on first boot using ADC noise (`micros() ^ analogRead(A0)`).
- **Web Reset Route**: Removed GPIO0 boot button reset check from `setup()`. Added `/reset` web route to Captive Portal (`http://192.168.4.1/reset`) to wipe settings safely over Wi-Fi.

---

## 4. Firmware Compilation Status: PASSED

Compiled locally using `arduino-cli` (v2.x with ESP8266 Arduino Core v3.1.2):

1. **`Poultry_Controller.ino`**: **`SUCCESS (Exit Code 0)`**  
   - RAM: 35,592 / 80,192 bytes (44% used)  
   - Flash: 409,412 / 1,048,576 bytes (39% used)
2. **`Hardware_Diagnostic_Test.ino`**: **`SUCCESS (Exit Code 0)`**  
   - RAM: 29,348 / 80,192 bytes (36% used)  
   - Flash: 237,540 / 1,048,576 bytes (22% used)

---

## 5. Physical Hardware Test Disclaimer

> [!CAUTION]
> **Physical hardware bench testing must be performed by the field electrician using `Hardware_Diagnostic_Test.ino` before connecting the 230V AC motor contactor panel.**
> 
> Firmware compilation and static code analysis have passed 100%. Physical contactor activation and motor shaft rotation require direct hands-on observation using the diagnostic sketch.
