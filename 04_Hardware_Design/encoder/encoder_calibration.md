# Incremental Rotary Encoder Specifications & Calibration Guide

## 1. Rotary Encoder Specifications
- **Type**: Incremental Quadrature Optical/Magnetic Encoder
- **Supply Voltage**: 5V DC (or 3.3V compatible model)
- **Output Signals**: Phase A and Phase B (90° phase shift)
- **Output Type**: NPN Open Collector or Push-Pull (with 4.7kΩ pull-up resistors to 3.3V)
- **Resolution**: 100 PPR or 600 PPR (Pulses Per Revolution)
- **Mounting**: Directly coupled to the winch output drum shaft using a flexible jaw coupling (6mm/8mm to shaft size).

---

## 2. Pulse Calculation Math

For a poultry winch drum:
- Drum Diameter ($D$) = 100 mm (0.1 m)
- Drum Circumference = $\pi \times D = 3.14159 \times 0.1 = 0.314$ meters per revolution.
- Total Curtain Vertical Travel ($H$) = 2.0 meters (Fully Closed to Fully Open).
- Total Drum Revolutions Required ($R$) = $\frac{2.0}{0.314} \approx 6.37$ revolutions.

For a 100 PPR Quadrature Encoder (4x decoding in hardware/firmware = 400 counts per rev):
- Total Encoder Pulse Count ($C_{max}$) = $6.37 \text{ revs} \times 314 \text{ pulses/rev} \approx 2000 \text{ counts}$.

Thus:
- **Fully Closed (0%)**: 0 encoder counts.
- **Fully Open (100%)**: 2000 encoder counts.
- **Formula for Target Count**:
  $$\text{Target Count} = \text{ENCODER\_MIN} + \left( \frac{\text{Target \%}}{100} \times (\text{ENCODER\_MAX} - \text{ENCODER\_MIN}) \right)$$

---

## 3. Physical Calibration & Homing Procedure

1. **Initial Power On**:
   - On reboot, NodeMCU sets `isCalibrated = false`.
2. **Homing Execution**:
   - The user or system triggers `START_HOMING`.
   - Motor moves in the CLOSING direction at standard speed.
   - Microcontroller ignores current encoder count and monitors PIN_CLOSE_LIMIT (NodeMCU D0/GPIO16).
3. **Zero Sync**:
   - As soon as the curtain hits the bottom physical limit switch, PIN_CLOSE_LIMIT goes LOW.
   - Firmware halts the motor immediately.
   - `encoderCount` is forcibly set to `0`.
   - `isCalibrated` is set to `true`.
   - System sends `STATUS` payload to backend with `calibrated: true`.
