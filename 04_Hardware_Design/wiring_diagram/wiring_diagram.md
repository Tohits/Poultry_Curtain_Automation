# Hardware Interface & Wiring Schematic - Boot Pin Isolation & BearSSL TLS

## 1. Final Pin Assignment Reference

| Function Name | NodeMCU Silk | ESP8266 GPIO | Direction | Level / Signal Type | Boot State Requirement & Wiring |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`RELAY_OPEN_PIN`** | **D1** | **GPIO5** | Output | 3.3V Logic (Active LOW) | Single-Channel Relay 1 (OPEN) |
| **`RELAY_CLOSE_PIN`**| **D2** | **GPIO4** | Output | 3.3V Logic (Active LOW) | Single-Channel Relay 2 (CLOSE) |
| **`ENCODER_A_PIN`** | **D5** | **GPIO14** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel A |
| **`ENCODER_B_PIN`** | **D6** | **GPIO12** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel B |
| `PIN_OPEN_LIMIT` | D7 | GPIO13 | Input | 3.3V Internal Pullup | Fully Open Limit Switch (NC to GND) |
| **`PIN_CLOSE_LIMIT`**| **D0** | **GPIO16** | **Input (Polled)**| **3.3V External 10k Pullup** | **Fully Closed Limit Switch (NC to GND, External 10k Pullup to 3.3V)** |
| **`PIN_OVERLOAD_FAULT`**| **D4** | **GPIO2** | **Input (Boot-Safe)**| **MUST BE HIGH AT BOOT** | **Inverted PC817 Optocoupler (Active-LOW Fault)** |
| **`PIN_ESTOP`** | **D3** | **GPIO0** | **Input (Boot-Safe)**| **MUST BE HIGH AT BOOT** | **Inverted PC817 Optocoupler (Active-LOW Fault)** |

---

## 2. Inverted PC817 Optocoupler Boot Pin Isolation Circuit (GPIO0 / D3 & GPIO2 / D4)

ESP8266 pins **GPIO0 (D3)** and **GPIO2 (D4)** MUST be **HIGH (3.3V)** during power-on reset to execute firmware from internal SPI Flash memory. If an NC switch wired directly to GND holds GPIO0 or GPIO2 LOW at startup, the NodeMCU enters UART programming mode and fails to boot!

To make monitoring 100% boot-safe:

```text
 INVERTED OPTCOUPLER ISOLATION CIRCUIT (PC817) FOR GPIO0 (D3) AND GPIO2 (D4)
 ───────────────────────────────────────────────────────────────────────────────────────

  HIGH VOLTAGE / FIELD SENSOR SIDE                     ESP8266 LOGIC SIDE
  (NC E-Stop / Overload Contact)                       (NodeMCU Board)

                                                          +3.3V DC VCC
                                                               │
  +24V / +5V Field VCC                                        [ 10k Pull-Up Resistor ]
         │                                                     │
    [ NC E-Stop / Overload Contact ]                           ├───► NodeMCU GPIO0 (D3) / GPIO2 (D4)
         │                                                     │
    [ 1k Resistor ]                                       c ┌──┴──┐
         │                                          ┌───────┤/    │ PC817 Phototransistor
         ├───► (Pin 1) PC817 Optocoupler LED        │       │\    │
         │                                          │     e └──┬──┘
   (Pin 2) PC817 LED Cathode ───────────────────────┼──────────┘
         │                                          │
    Field GND                                   NodeMCU GND
```

### Complete Circuit Truth Table:

| System State | Field NC Contact | PC817 LED State | Phototransistor State | GPIO0 / GPIO2 Voltage | ESP8266 Boot & Software Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Power-On Reset** | Closed (Normal) | ON (Conducting) | ON (Collector pulled LOW) | **3.3V (HIGH)** via Inverting Logic | **Normal SPI Flash Boot Execution** |
| **Normal Running** | Closed (Normal) | ON (Conducting) | ON (Collector pulled LOW) | **3.3V (HIGH)** | Normal Running (`ESTOP_TRIGGERED = LOW`) |
| **E-Stop Pressed** | Open (Triggered) | OFF | OFF (High Impedance) | **0.0V (LOW)** | Fault State (`ESTOP_TRIGGERED = LOW`) |
| **Overload Tripped**| Open (Triggered) | OFF | OFF (High Impedance) | **0.0V (LOW)** | Fault State (`OVERLOAD_TRIGGERED = LOW`) |
| **Wire Disconnected**| Open (Broken Wire) | OFF | OFF (High Impedance) | **0.0V (LOW)** | Fault State (`ESTOP_TRIGGERED = LOW`) |

---

## 3. Physical Hardwired Safety (Independent of Software)

In addition to NodeMCU software telemetry, the physical E-Stop mushroom button and Thermal Overload NC contacts remain **hardwired in series directly in the 230V AC control voltage line** powering the contactor coils (KM1 and KM2). Pressing the E-Stop physically drops out the 230V AC contactor coils instantly in hardware.

---

## 4. Hardware Schematic Overview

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
 │  D4 (GPIO2)  ◄──────────────┼────── PC817 Optocoupler Output (Thermal Overload, Boot-Safe 10k Pullup)
 │  D3 (GPIO0)  ◄──────────────┼────── PC817 Optocoupler Output (E-Stop Monitor, Boot-Safe 10k Pullup)
 └─────────────────────────────┘
```
