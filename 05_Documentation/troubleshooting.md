# Diagnostic & Troubleshooting Guide

## 1. Fault Matrix & Resolution

| Error / Fault Reason | Cause | Resolution |
| :--- | :--- | :--- |
| `ENCODER_STALL_NO_PULSES_DETECTED` | Motor relay activated but encoder count stopped updating for >3s. Motor stalled, shaft coupling loose, or encoder wire disconnected. | 1. Inspect encoder coupling on winch shaft.<br>2. Check 3.3V power to encoder.<br>3. Check D5/D6 wiring.<br>4. Check thermal overload trip. |
| `ENCODER_DIRECTION_REVERSE_MISMATCH` | Motor energizing OPEN, but encoder count is decreasing (or vice versa). | Swap Channel A (D5) and Channel B (D6) wiring, or swap OPEN/CLOSE relay wires. |
| `MOTOR_RUN_TIMEOUT_EXCEEDED` | Motor ran longer than 120 seconds without reaching target count or limit switch. | 1. Check for mechanical binding on winch.<br>2. Increase `MAX_MOTOR_RUN_TIME_MS` if curtain travel is longer. |
| `EMERGENCY_STOP_BUTTON_PRESSED` | Hardware E-stop button engaged (GPIO0 pulled LOW). | Twist and release Emergency Stop button, then click "Clear Fault". |
| `MOTOR_THERMAL_OVERLOAD_TRIPPED` | Overload relay auxiliary contact tripped due to excessive motor current draw. | 1. Check motor temperature.<br>2. Check for mechanical obstruction.<br>3. Reset thermal overload dial. |
| `HARDWARE_INTERLOCK_PREVENTED_DUAL_RELAY` | Firmware attempted to energize both relays at once. | Software bug protection activated. Safe shutdown enforced automatically. |

---

## 2. Network & WebSocket Diagnostics

- **NodeMCU Cannot Connect to Wi-Fi**:
  - Verify `WIFI_SSID` and `WIFI_PASSWORD` in `config.h`.
  - NodeMCU only supports 2.4 GHz Wi-Fi networks (5 GHz is not supported).
- **WebSocket Connection Rejection (`401 Unauthorized`)**:
  - Verify `DEVICE_JWT_TOKEN` in `config.h`.
  - Ensure `JWT_SECRET` on Render backend matches the key used to sign the device token.
- **Render Backend Free Tier Spindown**:
  - Render free tier web services spin down after 15 minutes of inactivity.
  - The NodeMCU ping/heartbeat keeps the connection alive. If backend spins down, NodeMCU auto-reconnects once backend wakes up (~30s).
