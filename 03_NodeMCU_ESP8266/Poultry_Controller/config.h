#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. DEVICE IDENTIFICATION & AUTHENTICATION
// ==========================================
#define DEVICE_ID           "POULTRY_001"
#define DEVICE_JWT_TOKEN    "YOUR_DEVICE_SPECIFIC_JWT_TOKEN"

// ==========================================
// 2. WI-FI CONFIGURATION
// ==========================================
#define WIFI_SSID           "YOUR_FARM_WIFI_SSID"
#define WIFI_PASSWORD       "YOUR_FARM_WIFI_PASSWORD"
#define WIFI_RECONNECT_MS   10000   // Wi-Fi connection retry interval (ms)

// ==========================================
// 3. WEBSOCKET SERVER CONFIGURATION (WSS)
// ==========================================
#define WS_HOST             "YOUR-RENDER-BACKEND.onrender.com"
#define WS_PORT             443
#define WS_PATH             "/ws"
#define WS_USE_SSL          true

// SHA-1 Fingerprint of Render SSL Certificate
#define RENDER_SSL_FINGERPRINT "00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00"

// WebSocket Backoff & Telemetry Timers
#define WS_MIN_RECONNECT_INTERVAL_MS  2000
#define WS_MAX_RECONNECT_INTERVAL_MS  60000
#define HEARTBEAT_INTERVAL_MS         5000

// ==========================================
// 4. GPIO PIN ASSIGNMENTS (NodeMCU ESP8266)
// ==========================================
// TWO SEPARATE SINGLE-CHANNEL RELAY MODULES:
// Relay 1 OPEN: NodeMCU D1 / GPIO5
// Relay 2 CLOSE: NodeMCU D2 / GPIO4
#define PIN_OPEN_RELAY      5   // NodeMCU D1 (GPIO5) - Low-Voltage Control for Contactor KM1 (OPEN)
#define PIN_CLOSE_RELAY     4   // NodeMCU D2 (GPIO4) - Low-Voltage Control for Contactor KM2 (CLOSE)

// ENCODER INTERRUPT PINS:
#define PIN_ENCODER_A       14  // NodeMCU D5 (GPIO14) - Encoder Channel A Interrupt
#define PIN_ENCODER_B       12  // NodeMCU D6 (GPIO12) - Encoder Channel B Interrupt

// PHYSICAL SENSORS & SAFETY INPUT PINS:
#define PIN_OPEN_LIMIT      13  // NodeMCU D7 (GPIO13) - Fully Open Physical Limit Switch (NC)
#define PIN_CLOSE_LIMIT     16  // NodeMCU D0 (GPIO16) - Fully Closed Physical Limit Switch (NC)
#define PIN_OVERLOAD_FAULT  2   // NodeMCU D4 (GPIO2)  - Thermal Overload Relay Trip Signal
#define PIN_ESTOP           0   // NodeMCU D3 (GPIO0)  - Emergency Stop Push Button (NC)

// ==========================================
// 5. RELAY MODULE POLARITY & OPERATION
// ==========================================
// Configurable logic for Single-Channel Relay Modules:
// Set true for Active-LOW modules (energize on LOW signal, default for most 5V relay boards)
// Set false for Active-HIGH modules (energize on HIGH signal)
#define RELAY_ACTIVE_LOW    true

// Helper macros for explicit Relay Signal Levels
#define RELAY_STATE_ON   (RELAY_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_STATE_OFF  (RELAY_ACTIVE_LOW ? HIGH : LOW)

// Input pin trigger levels
#define LIMIT_SWITCH_TRIGGERED  LOW
#define ESTOP_TRIGGERED         LOW
#define OVERLOAD_TRIGGERED      LOW

// ==========================================
// 6. ENCODER & CALIBRATION PARAMETERS
// ==========================================
#define ENCODER_MIN_COUNT   0       // Fully Closed (0%)
#define ENCODER_MAX_COUNT   2000    // Fully Open (100%) - Measured pulses on winch drum shaft
#define POSITION_TOLERANCE  10      // Deadband hysteresis window for motor cutoff (pulses)

// ==========================================
// 7. MOTOR TIMINGS & SAFETY PARAMETERS
// ==========================================
// Minimum interlock pause duration before direction change (Must be >= 500 ms)
#define MOTOR_DEAD_TIME_MS      1000
#define MAX_MOTOR_RUN_TIME_MS   120000  // Maximum continuous motor run limit before fault (120s)
#define ENCODER_STALL_TIMEOUT_MS 3000   // Max duration without encoder pulses while relay active (3s)

#endif // CONFIG_H
