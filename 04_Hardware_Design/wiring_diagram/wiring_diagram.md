# Hardware Interface & Wiring Diagram - Final Pin Assignments

## Final Pin Configuration Reference

| Function Name | NodeMCU Silk | ESP8266 GPIO | Direction | Level / Signal Type | Description |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`RELAY_OPEN_PIN`** | **D1** | **GPIO5** | Output | 3.3V Logic (Active LOW/HIGH) | Single-Channel Relay 1 (Contactor KM1) |
| **`RELAY_CLOSE_PIN`**| **D2** | **GPIO4** | Output | 3.3V Logic (Active LOW/HIGH) | Single-Channel Relay 2 (Contactor KM2) |
| **`ENCODER_A_PIN`** | **D5** | **GPIO14** | Input | Hardware Interrupt (Pull-Up) | Quadrature Encoder Channel A |
| **`ENCODER_B_PIN`** | **D6** | **GPIO12** | Input | Hardware Interrupt (Pull-Up) | Quadrature Encoder Channel B |
| `PIN_OPEN_LIMIT` | D7 | GPIO13 | Input | 3.3V Pull-Up | Fully Open Physical Limit Switch (NC) |
| `PIN_CLOSE_LIMIT` | D0 | GPIO16 | Input | 3.3V Pull-Up | Fully Closed Physical Limit Switch (NC) |
| `PIN_OVERLOAD_FAULT`| D4 | GPIO2 | Input | 3.3V Pull-Up | Motor Thermal Overload Trip Signal |
| `PIN_ESTOP` | D3 | GPIO0 | Input | 3.3V Pull-Up | Hardwired Emergency Stop Push Button |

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
 │  D5 (GPIO14) ◄──────────────┼────── Encoder Channel A Signal (3.3V Conditioned)
 │  D6 (GPIO12) ◄──────────────┼────── Encoder Channel B Signal (3.3V Conditioned)
 │                             │
 │  D7 (GPIO13) ◄──────────────┼────── Fully Open Limit Switch (NC)
 │  D0 (GPIO16) ◄──────────────┼────── Fully Closed Limit Switch (NC)
 │                             │
 │  D4 (GPIO2)  ◄──────────────┼────── Thermal Overload Trip Signal (Aux Contact 95-96)
 │  D3 (GPIO0)  ◄──────────────┼────── Emergency Stop Push Button (NC Contact)
 └─────────────────────────────┘
```

---

## ⚡ Rotary Encoder Signal Conditioning

The NodeMCU ESP8266 GPIO pins operate on **3.3V logic max (3.6V limit)**. Standard industrial rotary encoders operate on 5V to 24V DC.

### Option A: 5V NPN Open-Collector Encoder (Recommended)
- Connect Encoder VCC to +5V DC.
- Connect Encoder GND to Common Power Ground.
- Connect Channel A to `ENCODER_A_PIN` (D5 / GPIO14).
- Connect Channel B to `ENCODER_B_PIN` (D6 / GPIO12).
- Enable internal pull-ups (`INPUT_PULLUP` in firmware) or add **4.7kΩ external pull-up resistors** between each channel pin and 3.3V VCC.

### Option B: 5V Push-Pull / Line-Driver Encoder
- Use a **Logic Level Shifter** (e.g. 74AHCT125 or bi-directional BSS138 level shifter) or a simple **Voltage Divider** (1kΩ / 2kΩ resistors) on Channel A and Channel B to scale 5V pulses down to 3.3V peak.

### Software Glitch Suppression
- Firmware ISR includes a `micros()` software debounce window (`ENCODER_DEBOUNCE_US = 5us`) to filter contact bounce and high-frequency electrical spikes caused by motor starter contactors.
