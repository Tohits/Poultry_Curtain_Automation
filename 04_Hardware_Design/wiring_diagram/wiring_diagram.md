# Hardware Interface & Wiring Diagram - Final Specifications

## Final Pin Configuration Reference

| Function Name | NodeMCU Silk | ESP8266 GPIO | Direction | Level / Signal Type | Description |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`RELAY_OPEN_PIN`** | **D1** | **GPIO5** | Output | 3.3V Logic (Active LOW/HIGH) | Single-Channel Relay 1 (Contactor KM1) |
| **`RELAY_CLOSE_PIN`**| **D2** | **GPIO4** | Output | 3.3V Logic (Active LOW/HIGH) | Single-Channel Relay 2 (Contactor KM2) |
| **`ENCODER_A_PIN`** | **D5** | **GPIO14** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel A |
| **`ENCODER_B_PIN`** | **D6** | **GPIO12** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel B |
| `PIN_OPEN_LIMIT` | D7 | GPIO13 | Input | 3.3V Internal Pullup | Fully Open Limit Switch (NC, Fail-Safe) |
| **`PIN_CLOSE_LIMIT`**| **D0** | **GPIO16** | **Input (Polled)**| **3.3V External 10k Pullup** | **Fully Closed Limit Switch (NC, Polled)** |
| `PIN_OVERLOAD_FAULT`| D4 | GPIO2 | Input | 3.3V Internal Pullup / Opto | Motor Thermal Overload Monitor |
| `PIN_ESTOP` | D3 | GPIO0 | Input | 3.3V Internal Pullup / Opto | Emergency Stop Push Button Monitor |

---

## Fail-Safe Normally Closed (NC) Wiring & Wire Disconnection Safety

```text
 3.3V DC VCC
     │
    [ Pull-Up Resistor (Internal or External 10k) ]
     │
     ├───► To NodeMCU Input Pin (GPIO)
     │
 [ Normally Closed (NC) Limit Switch or E-Stop Button ]
     │
    GND
```

### Circuit Operation:
1. **Normal Operating State (NC Switch Closed / Wire Intact)**:
   - Current flows through the NC switch to GND.
   - GPIO Pin voltage is pulled to **0V (LOW)**.
2. **Triggered / Activated State (Limit Hit / E-Stop Pressed)**:
   - NC contact opens.
   - Pull-Up resistor pulls GPIO pin to **3.3V (HIGH)**.
3. **Wire Disconnection / Broken Wire Fault**:
   - If a sensor wire disconnects, cuts, or loose terminal occurs, current path to GND is broken.
   - Pull-Up resistor pulls GPIO pin to **3.3V (HIGH)**.
   - **Result**: The system immediately detects `HIGH` as a fault/limit state and halts motor relays instantly (**Fail-Safe Protection**).

---

## ESP8266 Boot Pin Isolation (GPIO0 / D3 & GPIO2 / D4)

- **ESP8266 Boot Requirement**: Pins GPIO0 (D3) and GPIO2 (D4) MUST be held **HIGH** during power-up/reset to boot from internal SPI Flash. If held LOW at boot, the ESP8266 enters UART download mode or fails to boot!
- **Wiring Rule**:
  - The Emergency Stop and Thermal Overload monitoring inputs connected to GPIO0 and GPIO2 use optocoupler isolation or active-HIGH pull-up conditioning so the pins are pulled **HIGH to 3.3V during power-on reset**, guaranteeing normal flash boot!
  - **Independent Physical Hardwiring**: In addition to NodeMCU monitoring, the physical E-Stop button and Overload NC contacts remain hardwired in series directly cutting 230V AC control voltage to the contactor coils (independent of software).

---

## Hardware Schematic Overview

```text
 HIGH VOLTAGE POWER CIRCUIT (230V AC Single Phase)
 ───────────────────────────────────────────────────────────────────────────────────────
 230V AC Line (L) ────[ Main Circuit Breaker MCB 16A ]───┐
 230V AC Neutral (N) ────────────────────────────────────┼───────────────────┐
                                                         │                   │
                                                  ┌──────┴──────┐     ┌──────┴──────┐
                                                  │ Contactor   │     │ Contactor   │
                                                  │ KM1 (OPEN)  │     │ KM2 (CLOSE) │
                                                  └──────┬──────┘     └──────┬──────┘
                                                         │                   │
                                                  ┌──────┴───────────────────┴──────┐
                                                  │   Thermal Overload Relay (OL1)  │
                                                  └──────┬──────────────────────────┘
                                                         │
                                                  ┌──────┴──────────────────────────┐
                                                  │  1 HP 230V Single-Phase Motor   │
                                                  │     with Reversible Capacitor   │
                                                  └─────────────────────────────────┘

 LOW VOLTAGE CONTROL CIRCUIT (NodeMCU ESP8266 + Two Single-Channel Relay Modules)
 ───────────────────────────────────────────────────────────────────────────────────────

 ┌─────────────────────────────┐        Single-Channel Relay 1 (OPEN)     KM1 Contactor Coil
 │     NodeMCU ESP8266         │      ┌───────────────────────────────┐   ┌─────────────────┐
 │                             │      │  VCC ──► 5V DC Supply         │   │                 │
 │  D1 (GPIO5) ────────────────┼─────►│  IN  ──► Relay Trigger Input  │──►│ 230V Coil (KM1) │
 │                             │      │  GND ──► Common Ground        │   │                 │
 │                             │      └───────────────────────────────┘   └─────────────────┘
 │                             │
 │                             │        Single-Channel Relay 2 (CLOSE)    KM2 Contactor Coil
 │                             │      ┌───────────────────────────────┐   ┌─────────────────┐
 │                             │      │  VCC ──► 5V DC Supply         │   │                 │
 │  D2 (GPIO4) ────────────────┼─────►│  IN  ──► Relay Trigger Input  │──►│ 230V Coil (KM2) │
 │                             │      │  GND ──► Common Ground        │   │                 │
 │                             │      └───────────────────────────────┘   └─────────────────┘
 │                             │
 │  D5 (GPIO14) ◄──────────────┼────── Encoder Channel A Signal (3.3V Level Shifted)
 │  D6 (GPIO12) ◄──────────────┼────── Encoder Channel B Signal (3.3V Level Shifted)
 │                             │
 │  D7 (GPIO13) ◄──────────────┼────── Fully Open Limit Switch (NC to GND, Fail-Safe)
 │                             │
 │  D0 (GPIO16) ◄──────────────┼──┬─── Fully Closed Limit Switch (NC to GND, Fail-Safe)
 │                             │  │
 │                             │ [10k Resistor] ──► 3.3V DC (External Pullup for GPIO16)
 │                             │
 │  D4 (GPIO2)  ◄──────────────┼────── Thermal Overload Trip Signal (Boot-Safe Pullup)
 │  D3 (GPIO0)  ◄──────────────┼────── Emergency Stop Push Button (Boot-Safe Pullup)
 └─────────────────────────────┘
```
