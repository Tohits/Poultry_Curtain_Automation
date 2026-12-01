# Hardware Interface & Wiring Diagram - Two Single-Channel Relay Modules

## Electrical Control System Schematic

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
 │  D5 (GPIO14) ◄──────────────┼────── Encoder Channel A (3.3V Logic)
 │  D6 (GPIO12) ◄──────────────┼────── Encoder Channel B (3.3V Logic)
 │                             │
 │  D7 (GPIO13) ◄──────────────┼────── Fully Open Limit Switch (NC)
 │  D0 (GPIO16) ◄──────────────┼────── Fully Closed Limit Switch (NC)
 │                             │
 │  D4 (GPIO2)  ◄──────────────┼────── Thermal Overload Trip Signal (Aux Contact 95-96)
 │  D3 (GPIO0)  ◄──────────────┼────── Emergency Stop Push Button (NC Contact)
 └─────────────────────────────┘
```

---

## Single-Channel Relay Output Table

| Operation | NodeMCU Pin | Relay 1 (OPEN) | Relay 2 (CLOSE) | Motor Reversing Contactor |
| :--- | :--- | :--- | :--- | :--- |
| **Opening** | D1 / GPIO5 | **ON** | **OFF** | KM1 Energized, KM2 De-energized |
| **Closing** | D2 / GPIO4 | **OFF** | **ON** | KM2 Energized, KM1 De-energized |
| **Stop** | -- | **OFF** | **OFF** | KM1 & KM2 Both De-energized |
| **Fault / E-Stop** | -- | **OFF** | **OFF** | KM1 & KM2 Both De-energized |

---

## Critical Safety & Interlocking Rules

1. **Low-Voltage Isolation**: The two single-channel relay modules act as low-voltage control switches for the contactor coils (230V AC or 24V DC control transformer). The 1 HP motor current NEVER flows through the NodeMCU or relay board directly.
2. **Electrical Interlocking (Hardware)**:
   - Wire the Normally Closed (NC) auxiliary contact of Contactor KM1 in series with the coil of KM2.
   - Wire the NC auxiliary contact of Contactor KM2 in series with the coil of KM1.
   - Result: Even if one relay fails in closed position, the opposite contactor CANNOT physically energize.
3. **Mechanical Interlock Block**: A mechanical interlock slider is installed between KM1 and KM2 to physically block simultaneous plunger movement.
4. **Physical Emergency Stop**: The E-Stop push button directly cuts AC control voltage to the contactor coils in hardware, independent of software.
