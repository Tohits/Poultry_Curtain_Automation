# System Architecture & Technical Specifications

## 1. High-Level Architecture Diagram

```text
 ┌───────────────────────────┐          WSS (TLS)          ┌───────────────────────────┐
 │                           │ ◄─────────────────────────► │                           │
 │   Next.js 14 Web App      │                             │    Render Cloud Gateway   │
 │   (Hosted on Vercel)      │ ◄─────────────────────────► │    (Node.js + Express)    │
 │                           │       REST / WebSockets     │                           │
 └───────────────────────────┘                             └─────────────▲─────────────┘
                                                                         │
                                                                   WSS (TLS BearSSL)
                                                                Device JWT Auth
                                                                         │
                                                           ┌─────────────▼─────────────┐
                                                           │                           │
                                                           │    NodeMCU ESP8266 Board  │
                                                           │                           │
                                                           └─────────────┬─────────────┘
                                                                         │
                                                       ┌─────────────────┴─────────────────┐
                                                       │                                   │
                                            GPIO Digital Control                Hardware Interrupts
                                                       │                                   │
                                           ┌───────────▼───────────┐           ┌───────────▼───────────┐
                                           │ Optocoupled Relays &  │           │ Quadrature Encoder A/B│
                                           │ Reversing Contactors  │           │ Physical Limit Switch │
                                           └───────────┬───────────┘           └───────────────────────┘
                                                       │
                                           ┌───────────▼───────────┐
                                           │  1 HP 230V AC Motor   │
                                           │  & Winch Mechanism    │
                                           └───────────────────────┘
```

---

## 2. Firmware State Machine

```mermaid
stateDiagram-v2
    [*] --> UNCALIBRATED: Power On / Reboot
    UNCALIBRATED --> HOMING: START_HOMING Command Received
    HOMING --> STOPPED: Closed Limit Switch Hit (Reset Count = 0, Calibrated = True)
    
    STOPPED --> OPENING: SET_POSITION (Target > Current)
    STOPPED --> CLOSING: SET_POSITION (Target < Current)
    
    OPENING --> STOPPED: Target Position Reached / Open Limit Hit / STOP Command
    CLOSING --> STOPPED: Target Position Reached / Closed Limit Hit / STOP Command
    
    OPENING --> FAULT: Timeout / Stall / Overload / E-Stop / Mismatch
    CLOSING --> FAULT: Timeout / Stall / Overload / E-Stop / Mismatch
    HOMING --> FAULT: Timeout / Stall / Overload / E-Stop / Mismatch
    
    FAULT --> STOPPED: CLEAR_FAULT Command Received
```

---

## 3. End-to-End Data Flow

1. **User Action**: The operator sets target slider to 70% on the Next.js Web App and clicks "Apply Position Target".
2. **Client to Backend**: Next.js sends JSON message over WSS:
   `{"type":"SET_POSITION", "deviceId":"POULTRY_001", "target":70, "commandId":"cmd_123"}`
3. **Backend Processing**: Node.js backend verifies JWT token, checks active connection for `POULTRY_001`, and forwards command over `wss://` connection to NodeMCU.
4. **NodeMCU Execution**:
   - Calculates target pulse count: `1400 pulses`.
   - Checks direction: `1400 > currentCount (e.g. 400)` -> set state to `MOTOR_OPENING`.
   - Checks dead-time delay: if previously closing, pauses for `1000ms`.
   - Energizes OPEN relay driver (NodeMCU D1 / GPIO5).
   - Quadrature ISR updates `encoderCount` in background.
5. **Target Hit**:
   - `encoderCount` reaches 1400.
   - De-energizes OPEN relay driver.
   - Sets state to `MOTOR_STOPPED`.
   - Sends `STATUS` payload to backend: `{"type":"STATUS", "position":70, "motorState":"stopped", "moving":false}`.
6. **Telemetry Update**: Backend broadcasts payload to Next.js Web App. UI updates slider gauge to 70% and status to "stopped".
