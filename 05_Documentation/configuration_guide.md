# System Configuration & Calibration Manual

## 1. Hardware Configuration Reference (`config.h`)

| Parameter | Default Value | Description |
| :--- | :--- | :--- |
| `RELAY_OPEN_PIN` | `5` (NodeMCU D1) | Control pin for Single-Channel Relay 1 (OPEN) |
| `RELAY_CLOSE_PIN` | `4` (NodeMCU D2) | Control pin for Single-Channel Relay 2 (CLOSE) |
| `ENCODER_A_PIN` | `14` (NodeMCU D5) | Quadrature Interrupt Channel A (INPUT_PULLUP) |
| `ENCODER_B_PIN` | `12` (NodeMCU D6) | Quadrature Interrupt Channel B (INPUT_PULLUP) |
| `PIN_OPEN_LIMIT` | `13` (NodeMCU D7) | Open Limit Switch Input (Internal Pullup) |
| `PIN_CLOSE_LIMIT` | `16` (NodeMCU D0) | Closed Limit Switch Input (**External 10k Pullup Required**) |
| `RELAY_ACTIVE_LOW` | `true` | Set `true` for Active-LOW relay modules, `false` for Active-HIGH |
| `ENCODER_MIN_COUNT` | `0` | Encoder count corresponding to 0% (Closed) |
| `ENCODER_MAX_COUNT` | `2000` | Encoder count corresponding to 100% (Open) |
| `POSITION_TOLERANCE` | `10` | Deadband pulse window (~0.5% travel margin) |
| `MOTOR_OVERSHOOT_COMPENSATION` | `3` | Pulses de-energized early to compensate for mechanical coasting |
| `ENCODER_DEBOUNCE_US` | `50` | Microsecond glitch suppression filter for noise immunity |

---

## 2. GPIO16 (D0) Hardware Setup Notice
- On ESP8266, **GPIO16 does NOT support internal `INPUT_PULLUP` or interrupts**.
- Connect an **external 10kΩ Pull-Up Resistor** between NodeMCU D0 (GPIO16) and 3.3V VCC.
- The Closed Limit Switch connects between D0 (GPIO16) and GND.
- The firmware continuously polls GPIO16 in the main safety loop (`checkSafetyAndLimits()`).

---

## 3. Mandatory Homing & Position Validation
- After power reset or reboot, `isCalibrated` is set to `false`.
- Target position commands (`SET_POSITION`) are rejected until `START_HOMING` is executed.
- Homing drives the motor in CLOSING direction until the bottom limit switch on GPIO16 triggers.
- Once triggered, `encoderCount` resets to `0`, `isCalibrated` becomes `true`, and normal position control resumes.
