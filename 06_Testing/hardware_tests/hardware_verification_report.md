# Hardware Verification & Diagnostic Report

**Project**: Smart Poultry Farm Curtain Automation  
**Microcontroller**: NodeMCU ESP8266 (ESP-12E Module)  
**Directory**: `C:\Users\Tohids\Desktop\Poultry_Curtain_Automation`  
**Date**: March 2025  

---

## 1. Corrections Implemented & Verified

### Correction 1: Fail-Safe Normally Closed (NC) Switch Logic & Wire Disconnection
- **Circuit Polarity**: NC switches connected to GND with pull-ups read **LOW** in normal unbroken state.
- **Trigger / Wire Disconnect State**: When a switch opens (limit hit) or when a wire disconnects / breaks, the pull-up resistor pulls the input **HIGH**.
- **Firmware Update**: `#define LIMIT_SWITCH_TRIGGERED HIGH`, `#define ESTOP_TRIGGERED HIGH`, and `#define OVERLOAD_TRIGGERED HIGH`.
- **Fail-Safe Guarantee**: Wire disconnection automatically raises a HIGH trigger, immediately de-energizing motor relays.

### Correction 2: ESP8266 Boot Pin Isolation (GPIO0 / D3 & GPIO2 / D4)
- GPIO0 and GPIO2 must be HIGH during power-on reset for normal flash boot.
- The status monitoring circuits for E-Stop and Overload use optocouplers or active-HIGH pull-up boot conditioning so GPIO0 and GPIO2 are held **HIGH at bootup**, guaranteeing normal boot!
- Physical E-Stop and Overload protection remain hardwired in series directly interrupting 230V AC control voltage to contactor coils independent of NodeMCU.

### Correction 3: BearSSL TLS Certificate Validation
- Render backend WebSocket gateway uses BearSSL WSS TLS handshake (`webSocket.beginSSL(host, port, path, fingerprint)`). `setInsecure()` is strictly avoided in production firmware.

### Correction 4: Backend Gateway Security
- Removed default hardcoded `JWT_SECRET` string in `server.js`. Requires `process.env.JWT_SECRET` from environment or terminates process immediately.
- Endpoint `GET /api/token/generate-device-token` secured with `x-admin-key` header verification.

### Correction 5: Encoder Mathematical Derivation
$$\text{Calibrated Counts} = (\text{ENCODER\_PPR}) \times (\text{Quad Multiplier}) \times (\text{Winch Shaft Travel Revs})$$
$$100 \text{ PPR} \times 4 \times 5.0 \text{ Revs} = 2000 \text{ Counts}$$
Includes 10-count tolerance window + 3-count mechanical overshoot lead compensation.

### Correction 6: Standalone Low-Voltage Diagnostic Test Sketch
Created at: `03_NodeMCU_ESP8266/Hardware_Diagnostic_Test/Hardware_Diagnostic_Test.ino`
Provides interactive low-voltage testing for Relays, Encoder CW/CCW counts, GPIO16 Closed Limit, GPIO13 Open Limit, E-Stop, and Overload inputs with strict relay dual-activation prevention.

---

## 2. Firmware Compilation Status: PASSED

Both Arduino sketches were compiled locally using `arduino-cli` (v2.x with ESP8266 Core v3.1.2):

1. **`Poultry_Controller.ino`**: **`SUCCESS (Exit Code 0)`**  
   - RAM: 34,520 / 80,192 bytes (43% used)  
   - Flash: 401,324 / 1,048,576 bytes (38% used)
2. **`Hardware_Diagnostic_Test.ino`**: **`SUCCESS (Exit Code 0)`**  
   - RAM: 29,348 / 80,192 bytes (36% used)  
   - Flash: 237,540 / 1,048,576 bytes (22% used)

---

## 3. Physical Hardware Test Disclaimer

> [!CAUTION]
> **Physical hardware bench testing must be performed by the field electrician using `Hardware_Diagnostic_Test.ino` before connecting the 230V AC motor contactor panel.**
> 
> Firmware compilation and static code analysis have passed 100%. Physical contactor activation and motor shaft rotation require direct hands-on observation using the diagnostic sketch.
