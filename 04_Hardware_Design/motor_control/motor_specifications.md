# 1 HP Motor & Reversing Contactor Specifications

## 1. Geared Motor Unit Specifications
- **Power Rating**: 1 HP (0.75 kW)
- **Operating Voltage**: 230V AC Single Phase, 50 Hz
- **Full Load Current (FLA)**: ~5.2 Amps
- **Starting Current (LRA)**: ~18 Amps
- **Gearbox Output Speed**: 15 - 30 RPM (High-torque output geared down for winch drum)
- **Duty Cycle**: S3 40% Intermittent Duty (Suitable for curtain movement operations)
- **Brake Mechanism**: Electromagnetic disc brake (Engages when power is removed to hold curtain in position)

---

## 2. Reversing Contactor Panel Configuration
To reverse a single-phase AC motor with a run/start capacitor, the polarity of either the main winding or auxiliary winding must be flipped.

### Component Selection:
- **Main Contactors**: Dual 3-Pole 230V AC Coil Contactors (e.g., Schneider LC1D09P7 or Siemens 3RT2015-1AP01)
- **Mechanical Interlock Block**: Mounted between KM1 and KM2 to prevent simultaneous closure
- **Thermal Overload Relay (OL1)**: Range 4.0A - 6.0A (Set to motor FLA of 5.2A)

### Control Circuit Interlocking Diagram:
```text
 230V AC Control Phase
         │
    [ E-Stop NC ]
         │
    [ Overload OL1 NC (95-96) ]
         │
         ├───[ OPEN Relay NO ]────[ KM2 Aux NC ]────( KM1 Coil - OPEN )
         │
         └───[ CLOSE Relay NO ]───[ KM1 Aux NC ]────( KM2 Coil - CLOSE )
```
