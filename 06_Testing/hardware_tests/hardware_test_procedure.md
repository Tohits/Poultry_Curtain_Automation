# Step-by-Step Bench & Hardware Testing Procedure

## Phase 1: Bench Test (Without 230V High Voltage Connected)

1. **Power Supply Check**:
   - Power NodeMCU via Micro-USB.
   - Verify 3.3V pin measures 3.30V ± 0.05V with multimeter.
2. **Relay Logic Check**:
   - Issue `SET_POSITION` to 100%.
   - Observe OPEN relay LED (NodeMCU D1 / GPIO5) lights up.
   - Issue `STOP` command.
   - Observe OPEN relay LED turns off immediately.
   - Issue `SET_POSITION` to 0%.
   - Observe CLOSE relay LED (NodeMCU D2 / GPIO4) lights up.
3. **Encoder Pulse Check**:
   - Manually rotate the encoder shaft by hand.
   - Observe raw `encoderCount` changing in the Serial Monitor and Web Dashboard console log.
4. **Limit Switch Trigger Test**:
   - While CLOSE relay LED is active, manually press the bottom limit switch.
   - Verify motor halts immediately, `encoderCount` resets to `0`, and state changes to `calibrated: true`.

---

## Phase 2: Live Motor & Contactor Test (With 230V High Voltage Connected)

1. **Reversing Interlock Verification**:
   - Ensure mechanical interlock block is installed between KM1 and KM2.
2. **First Homing Run**:
   - Press "Run Homing Cycle" on Web Dashboard.
   - Verify motor runs in CLOSING direction and stops smoothly when lower limit switch is triggered.
3. **Position Target Validation**:
   - Set target position to 50%.
   - Verify motor opens curtain to 50% travel mark and stops.
4. **Stall & Safety E-Stop Test**:
   - While curtain is opening, hit the Emergency Stop button.
   - Verify 230V contactor drops out instantly in hardware, and NodeMCU reports `EMERGENCY_STOP_BUTTON_PRESSED` fault.
