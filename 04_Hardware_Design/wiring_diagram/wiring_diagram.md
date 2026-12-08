# Hardware Interface & Wiring Schematic - Fail-Closed TLS & Boot Pin Isolation

## 1. Final Pin Assignment Reference

| Function Name | NodeMCU Silk | ESP8266 GPIO | Direction | Level / Signal Type | Boot State Requirement & Wiring |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`RELAY_OPEN_PIN`** | **D1** | **GPIO5** | Output | 3.3V Logic (Active LOW) | Single-Channel Relay 1 (OPEN) |
| **`RELAY_CLOSE_PIN`**| **D2** | **GPIO4** | Output | 3.3V Logic (Active LOW) | Single-Channel Relay 2 (CLOSE) |
| **`ENCODER_A_PIN`** | **D5** | **GPIO14** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel A |
| **`ENCODER_B_PIN`** | **D6** | **GPIO12** | Input | Hardware Interrupt (x4 Quad) | Quadrature Encoder Channel B |
| `PIN_OPEN_LIMIT` | D7 | GPIO13 | Input | 3.3V Internal Pullup | Fully Open Limit Switch (NC to GND) |
| **`PIN_CLOSE_LIMIT`**| **D0** | **GPIO16** | **Input (Polled)**| **3.3V External 10k Pullup** | **Fully Closed Limit Switch (NC to GND, External 10k Pullup to 3.3V)** |
| **`PIN_ESTOP`** | **RX** | **GPIO3** | **Input (Non-Strapping)**| **Safe Non-Strapping Pin** | **Optocoupled E-Stop Monitor (GPIO3/RX)** |
| **`PIN_OVERLOAD_FAULT`**| **D4** | **GPIO2** | **Input (Boot-Safe)**| **MUST BE HIGH AT BOOT** | **Inverted PC817 Optocoupler (GPIO2/D4)** |

---

## 2. PC817 Inverted Optocoupler Boot Pin Isolation Circuit

To isolate **GPIO0 / GPIO2 boot-strapping pins** and **Rx (GPIO3)** from field wiring while guaranteeing a **HIGH (3.3V) level during power-on reset**:

```text
 INVERTED OPTCOUPLER ISOLATION CIRCUIT (PC817) FOR GPIO3 (RX) AND GPIO2 (D4)
 ───────────────────────────────────────────────────────────────────────────────────────

  HIGH VOLTAGE / FIELD SENSOR SIDE                     ESP8266 LOGIC SIDE
  (NC E-Stop / Overload Contact)                       (NodeMCU Board)

                                                          +3.3V DC VCC
                                                               │
  +24V / +5V Field VCC                                        [ 10k Pull-Up Resistor ]
         │                                                     │
    [ NC E-Stop / Overload Contact ]                           ├───► NodeMCU GPIO3 (RX) / GPIO2 (D4)
         │                                                     │
    [ 1k Resistor ]                                       c ┌──┴──┐
         │                                          ┌───────┤/    │ PC817 Phototransistor
         ├───► (Pin 1) PC817 Optocoupler LED        │       │\    │
         │                                          │     e └──┬──┘
   (Pin 2) PC817 LED Cathode ───────────────────────┼──────────┘
         │                                          │
    Field GND                                   NodeMCU GND
```

### Verified Electrical Truth Table

| System State | Field NC Contact | PC817 LED State | Phototransistor State | GPIO Pin Voltage | NodeMCU Status & Firmware Logic |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Power-On Reset** | Closed (Normal) | ON (Conducting) | ON (Collector pulled LOW) | **3.3V (HIGH)** via Inverted Pullup | **Normal SPI Flash Boot Execution** |
| **Normal Running** | Closed (Normal) | ON (Conducting) | ON (Collector pulled LOW) | **3.3V (HIGH)** | Normal Running (`ESTOP_TRIGGERED = LOW`) |
| **E-Stop Pressed** | Open (Triggered) | OFF | OFF (High Impedance) | **0.0V (LOW)** | Fault State (`ESTOP_TRIGGERED = LOW`) |
| **Overload Tripped**| Open (Triggered) | OFF | OFF (High Impedance) | **0.0V (LOW)** | Fault State (`OVERLOAD_TRIGGERED = LOW`) |
| **Wire Disconnected**| Open (Broken Wire) | OFF | OFF (High Impedance) | **0.0V (LOW)** | Fault State (`ESTOP_TRIGGERED = LOW`) |

---

## 3. Strict BearSSL X.509 Root CA TLS Verification

1. **Fail-Closed NTP Time Synchronization**:
   Before initiating WSS connections, `syncNTPTime()` synchronizes UTC time via NTP (`pool.ntp.org`). If time sync fails, the firmware aborts the WSS connection (`[TLS FATAL ERROR] NTP time sync failed`).
2. **BearSSL `beginSslWithCA`**:
   Loads the complete **ISRG Root X1** CA certificate into `BearSSL::X509List rootCA(ROOT_CA_PEM)` and calls `webSocket.beginSslWithCA(host, WS_PORT, WS_PATH, &rootCA)`.
3. **Security Guarantee**: `setInsecure()` is strictly avoided. Connection fails closed if TLS certificate validation or NTP time sync fails.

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
 │  RX (GPIO3)  ◄──────────────┼────── PC817 Optocoupler Output (E-Stop Monitor, Non-Strapping Pin)
 └─────────────────────────────┘
```
