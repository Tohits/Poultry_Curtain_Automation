# Hardware Verification & Diagnostic Report

**Project**: Smart Poultry Farm Curtain Automation  
**Microcontroller**: NodeMCU ESP8266 (ESP-12E Module)  
**Directory**: `C:\Users\Tohids\Desktop\Poultry_Curtain_Automation`  
**Date**: March 2025  

---

## 1. GPIO Pin Inspection & Hardware Corrections

| Pin Name | NodeMCU Silk | ESP8266 GPIO | Level / Hardware Setup | Polling / Interrupt Mode | Notes / Corrections |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `RELAY_OPEN_PIN` | D1 | GPIO5 | 3.3V Active-LOW/HIGH | Software Output | Single-Channel Relay 1 (OPEN) |
| `RELAY_CLOSE_PIN`| D2 | GPIO4 | 3.3V Active-LOW/HIGH | Software Output | Single-Channel Relay 2 (CLOSE) |
| `ENCODER_A_PIN` | D5 | GPIO14 | 3.3V Input (Internal Pullup)| Hardware Interrupt (x4 Quad) | Channel A Quadrature Interrupt |
| `ENCODER_B_PIN` | D6 | GPIO12 | 3.3V Input (Internal Pullup)| Hardware Interrupt (x4 Quad) | Channel B Quadrature Interrupt |
| `PIN_OPEN_LIMIT` | D7 | GPIO13 | 3.3V Internal Pullup | Polled in Main Safety Loop | Fully Open Limit Switch (NC) |
| **`PIN_CLOSE_LIMIT`**| **D0** | **GPIO16** | **External 10k Pullup to 3.3V** | **Polled in Main Safety Loop** | **GPIO16 does NOT support internal pullup or hardware interrupts!** Switch connects to GND. Detected as LOW. |
| `PIN_OVERLOAD_FAULT`| D4 | GPIO2 | 3.3V Internal Pullup | Polled in Main Safety Loop | Thermal Overload Input |
| `PIN_ESTOP` | D3 | GPIO0 | 3.3V Internal Pullup | Polled in Main Safety Loop | Emergency Stop Push Button |

---

## 2. Encoder Output, Voltage & Direction Verification

- **Voltage Level Safety**: ESP8266 GPIO inputs operate on 3.3V logic max. 
  - For 5V NPN Open-Collector encoders: GPIO14/GPIO12 internal `INPUT_PULLUP` pulls open-collector outputs to 3.3V safely.
  - For 5V Push-Pull encoders: Requires an external **Logic Level Shifter** or 1kΩ/2kΩ voltage dividers.
- **Configurable Debounce Filter**: `ENCODER_DEBOUNCE_US = 50us` configured in `config.h` to suppress electrical spikes from motor contactors without missing pulses up to 20,000 quad edges/sec.
- **Quadrature Counting Mode**: **x4 Evaluation** (decodes transitions on both A & B channels).
  - CW rotation (Opening): Increments `encoderCount++`.
  - CCW rotation (Closing): Decrements `encoderCount--`.
- **Travel Calibration & Mechanical Coasting**:
  - Max travel: **2000 counts** (based on 6.37 winch drum revolutions).
  - Stopping tolerance: **10 counts** (~0.5% margin).
  - Mechanical Overshoot Lead: **3 counts** (`MOTOR_OVERSHOOT_COMPENSATION`) de-energizes relay 3 pulses early to compensate for brake coasting.

---

## 3. Homing & Backend/Frontend End-to-End Integration

- **Backend Integration**: Verified `START_HOMING` command handling in Render gateway (`server.js`).
- **Frontend Integration**: Verified `START_HOMING` button trigger in Next.js dashboard (`CurtainControl.js`).
- **Reset Safety**: On boot or reset, `isCalibrated` is initialized to `false`. Target position commands (`SET_POSITION`) are rejected until a homing cycle is completed against the GPIO16 limit switch.

---

## 4. Standalone Low-Voltage Diagnostic Test Sketch

A dedicated standalone diagnostic test sketch has been created at:  
`03_NodeMCU_ESP8266/Hardware_Diagnostic_Test/Hardware_Diagnostic_Test.ino`

This allows field testing via interactive Serial Monitor commands (at 115200 baud):
- Press `1`: Toggle Relay 1 (OPEN) ON/OFF
- Press `2`: Toggle Relay 2 (CLOSE) ON/OFF
- Press `e`: Read live quadrature encoder counts & direction
- Press `s`: Read live pin states for GPIO16 (Closed Limit), GPIO13 (Open Limit), GPIO0 (E-Stop), GPIO2 (Overload)
- Press `m`: Verify 70% target calculation math ($70\% \times 2000 = 1400$ pulses)

---

## 5. Firmware Compilation Status: PASSED

Both `Poultry_Controller.ino` and `Hardware_Diagnostic_Test.ino` were compiled locally using `arduino-cli`:
- **FQBN**: `esp8266:esp8266:nodemcuv2`
- **Build Status**: **`SUCCESS (Exit Code 0)`**
- **RAM Usage**: `34,120 / 80,192 bytes (42% used)`
- **Flash Usage**: `400,924 / 1,048,576 bytes (38% used)`

---

## 6. Physical Hardware Test Disclaimer & Next Stage

> [!CAUTION]
> **Physical hardware bench testing must be performed by the field engineer/electrician using the standalone diagnostic sketch before attaching the 230V AC motor contactor panel.**
> 
> Automated simulation and firmware compilation have passed 100%. Physical contactor activation and motor rotation require direct hands-on verification using the diagnostic sketch.
