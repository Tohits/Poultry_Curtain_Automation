# System Configuration & Calibration Manual

## 1. Parameter Configuration Reference (`config.h`)

| Parameter | Default Value | Description |
| :--- | :--- | :--- |
| `PIN_OPEN_RELAY` | `5` (NodeMCU D1) | Control pin for Single-Channel Relay 1 (OPEN) |
| `PIN_CLOSE_RELAY` | `4` (NodeMCU D2) | Control pin for Single-Channel Relay 2 (CLOSE) |
| `RELAY_ACTIVE_LOW` | `true` | Set `true` for Active-LOW relay modules, `false` for Active-HIGH |
| `WIFI_SSID` | `"YOUR_SSID"` | Farm Wi-Fi network SSID |
| `WIFI_PASSWORD` | `"YOUR_PASS"` | Farm Wi-Fi network password |
| `WS_HOST` | `"backend.onrender.com"` | WSS domain of Render backend gateway |
| `WS_PORT` | `443` | TLS port for WSS connections |
| `ENCODER_MIN_COUNT` | `0` | Encoder count corresponding to 0% (Closed) |
| `ENCODER_MAX_COUNT` | `2000` | Encoder count corresponding to 100% (Open) |
| `POSITION_TOLERANCE` | `10` | Deadband hysteresis tolerance window (in pulses) |
| `MOTOR_DEAD_TIME_MS` | `1000` | Direction change interlock pause (minimum 500 ms) |
| `MAX_MOTOR_RUN_TIME_MS` | `120000` | Continuous motor operation timeout limit (120s) |
| `ENCODER_STALL_TIMEOUT_MS` | `3000` | Max duration without encoder pulses while relay active (3s) |

---

## 2. Relay Module Polarity Calibration
- Test relay module trigger logic before connecting contactors.
- On boot, both Single-Channel Relay LEDs must remain **OFF**.
- If relay LEDs illuminate on boot, invert `RELAY_ACTIVE_LOW` in `config.h` (change `true` to `false` or vice versa).
