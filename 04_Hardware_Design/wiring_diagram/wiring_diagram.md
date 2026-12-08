# Hardware Interface & Wiring Diagram - Final Specifications

## Final Pin Configuration Reference

| Function Name | NodeMCU Silk | ESP8266 GPIO | Direction | Level / Signal Type | Description |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`RELAY_OPEN_PIN`** | **D1** | **GPIO5** | Output | 3.3V Logic (Active LOW/HIGH) | Single-Channel Relay 1 (Contactor KM1) |
| **`RELAY_CLOSE_PIN`**| **D2** | **GPIO4** | Output | 3.3V Logic (Active LOW/HIGH) | Single-Channel Relay 2 (Contactor KM2) |
| **`ENCODER_A_PIN`** | **D5** | **GPIO14** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel A |
| **`ENCODER_B_PIN`** | **D6** | **GPIO12** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel B |
| `PIN_OPEN_LIMIT` | D7 | GPIO13 | Input | 3.3V Internal Pullup | Fully Open Physical Limit Switch (NC) |
| **`PIN_CLOSE_LIMIT`**| **D0** | **GPIO16** | **Input (Polled)**| **3.3V External 10k Pullup** | **Fully Closed Limit Switch (NC, Polled)** |
| `PIN_OVERLOAD_FAULT`| D4 | GPIO2 | Input | 3.3V Internal Pullup | Motor Thermal Overload Trip Signal |
| `PIN_ESTOP` | D3 | GPIO0 | Input | 3.3V Internal Pullup | Hardwired Emergency Stop Push Button |

> **IMPORTANT GPIO16 (D0) HARDWARE NOTE:**  
> On the ESP8266 architecture, **GPIO16 (D0) does NOT support internal `INPUT_PULLUP` resistors or hardware interrupts**.  
> The active-LOW bottom limit switch connected to GPIO16 MUST be fitted with an **external 10kΩ Pull-Up resistor connected between GPIO16 and 3.3V VCC**. When the limit switch closes to GND, GPIO16 is pulled LOW and detected by continuous polling in the main loop (`checkSafetyAndLimits()`).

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
 │  D7 (GPIO13) ◄──────────────┼────── Fully Open Limit Switch (NC)
 │                             │
 │  D0 (GPIO16) ◄──────────────┼──┬─── Fully Closed Limit Switch (NC to GND)
 │                             │  │
 │                             │ [10k Resistor] ──► 3.3V DC (External Pullup for GPIO16)
 │                             │
 │  D4 (GPIO2)  ◄──────────────┼────── Thermal Overload Trip Signal (Aux Contact 95-96)
 │  D3 (GPIO0)  ◄──────────────┼────── Emergency Stop Push Button (NC Contact)
 └─────────────────────────────┘
```

---

## Rotary Encoder Voltage & Signal Conditioning Guide

1. **Voltage Warning**: Never connect 5V or 24V encoder signals directly to NodeMCU GPIO pins!
2. **NPN Open-Collector Encoders (5V)**:
   - Connect Encoder VCC to +5V, GND to GND.
   - Channel A to D5 (GPIO14), Channel B to D6 (GPIO12).
   - Use internal `INPUT_PULLUP` on GPIO14/GPIO12 to pull open-collector transistors up to 3.3V safely.
3. **5V Push-Pull / Line Driver Encoders**:
   - Use a **Logic Level Shifter** (e.g. 74AHCT125) or **1kΩ / 2kΩ Voltage Dividers** on Channel A & B outputs to scale 5V pulses down to 3.3V peak.
4. **Quadrature Decoding Math**:
   - Firmware uses **x4 Quadrature Edge Evaluation** (decodes transitions on both Channel A & B RISING and FALLING edges).
   - A 100 PPR physical encoder disc generates **400 quadrature counts per shaft revolution**.
   - Winch shaft travel of 6.37 revolutions = **2000 total encoder counts** from fully closed (0) to fully open (2000).
