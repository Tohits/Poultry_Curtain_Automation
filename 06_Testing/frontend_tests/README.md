# Frontend Test Cases & UI Verification

## Manual Test Cases

1. **Gateway Disconnection Simulation**:
   - Turn off backend server.
   - Verify web dashboard status updates to "Gateway Offline" with red badge.
2. **Device Offline Indicator**:
   - Disconnect NodeMCU power.
   - Verify web dashboard shows "NodeMCU Offline" with yellow badge.
3. **Slider Position Target Command**:
   - Move target slider to 70% and click "Apply Position Target".
   - Verify WSS sends JSON: `{"type":"SET_POSITION", "target":70}`.
4. **Emergency Stop Response**:
   - Click "EMERGENCY STOP MOTOR".
   - Verify instant transmission of `{"type":"STOP"}` payload and immediate GUI log display.
