#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. DEVICE IDENTIFICATION & DEFAULT AUTH
// ==========================================
#define DEVICE_ID           "POULTRY_001"
#define DEFAULT_JWT_TOKEN   "YOUR_DEVICE_SPECIFIC_JWT_TOKEN"

// ==========================================
// 2. CAPTIVE PORTAL ACCESS POINT CONFIG
// ==========================================
#define AP_SSID             "Poultry-Curtain-AP"
#define AP_PASSWORD         "12345678"          // Minimum 8 characters for WPA2
#define AP_CONNECT_TIMEOUT  25000               // Timeout trying to connect to saved Wi-Fi before opening AP (ms)
#define EEPROM_SIZE         512                 // EEPROM memory allocation size

// ==========================================
// 3. WI-FI & WEBSOCKET DEFAULT SERVER CONFIG (WSS)
// ==========================================
#define WIFI_RECONNECT_MS   10000               // Wi-Fi reconnection retry interval (ms)
#define DEFAULT_WS_HOST     "YOUR-RENDER-BACKEND.onrender.com"
#define WS_PORT             443
#define WS_PATH             "/ws"
#define WS_USE_SSL          true

// SHA-1 Fingerprint of Render SSL Certificate (20 bytes array)
const uint8_t RENDER_SSL_FINGERPRINT[20] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// WebSocket Backoff & Telemetry Timers
#define WS_MIN_RECONNECT_INTERVAL_MS  2000
#define WS_MAX_RECONNECT_INTERVAL_MS  60000
#define HEARTBEAT_INTERVAL_MS         5000

// ==========================================
// 4. HARDWARE PIN ASSIGNMENTS (NodeMCU ESP8266)
// ==========================================
// RELAY OUTPUTS (TWO SINGLE-CHANNEL RELAYS):
#define RELAY_OPEN_PIN      5   // NodeMCU D1 (GPIO5) - Control for Contactor KM1 (OPEN)
#define RELAY_CLOSE_PIN     4   // NodeMCU D2 (GPIO4) - Control for Contactor KM2 (CLOSE)

// QUADRATURE ROTARY ENCODER INTERRUPT PINS:
#define ENCODER_A_PIN       14  // NodeMCU D5 (GPIO14) - Encoder Channel A Interrupt (INPUT_PULLUP)
#define ENCODER_B_PIN       12  // NodeMCU D6 (GPIO12) - Encoder Channel B Interrupt (INPUT_PULLUP)

// SENSORS & SAFETY INPUT PINS:
#define PIN_OPEN_LIMIT      13  // NodeMCU D7 (GPIO13) - Fully Open Physical Limit Switch (NC, Internal Pullup)
#define PIN_CLOSE_LIMIT     16  // NodeMCU D0 (GPIO16) - Fully Closed Physical Limit Switch (NC)
                                // NOTE: GPIO16 does NOT support internal INPUT_PULLUP or interrupts on ESP8266!
                                // Requires an EXTERNAL 10k ohm Pull-Up resistor to 3.3V. Polled in main loop.
#define PIN_OVERLOAD_FAULT  2   // NodeMCU D4 (GPIO2)  - Thermal Overload Trip Signal (Internal Pullup)
#define PIN_ESTOP           0   // NodeMCU D3 (GPIO0)  - Emergency Stop Push Button (NC, Internal Pullup)

// ==========================================
// 5. RELAY MODULE POLARITY & OPERATION
// ==========================================
#define RELAY_ACTIVE_LOW    true

#define RELAY_STATE_ON   (RELAY_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_STATE_OFF  (RELAY_ACTIVE_LOW ? HIGH : LOW)

#define LIMIT_SWITCH_TRIGGERED  LOW
#define ESTOP_TRIGGERED         LOW
#define OVERLOAD_TRIGGERED      LOW

// ==========================================
// 6. ENCODER SIGNAL CONDITIONING & CALIBRATION
// ==========================================
// Quadrature Decoding Mode: x4 (State transitions on both Channels A & B RISING/FALLING edges)
#define ENCODER_PPR         100     // Pulses Per Revolution (Physical disc slots)
#define ENCODER_MIN_COUNT   0       // Fully Closed (0%)
#define ENCODER_MAX_COUNT   2000    // Fully Open (100%) - Based on 6.37 revolutions of winch drum shaft
#define POSITION_TOLERANCE  10      // Deadband stopping window (10 counts = ~0.5% travel margin)
#define MOTOR_OVERSHOOT_COMPENSATION 3 // Coasting pulse lead offset (de-energizes relay 3 pulses early)

// Configurable Noise Filter:
// Max expected frequency @ 30 RPM winch speed = ~200 quad edges/sec (5000 us edge spacing).
// 50 us debounce suppresses high-frequency motor starter spikes without missing pulses.
#define ENCODER_DEBOUNCE_US 50

// ==========================================
// 7. MOTOR TIMINGS & SAFETY PARAMETERS
// ==========================================
#define MOTOR_DEAD_TIME_MS      1000    // Interlock pause duration before direction change (ms)
#define MAX_MOTOR_RUN_TIME_MS   120000  // Continuous motor operation timeout limit (120s)
#define ENCODER_STALL_TIMEOUT_MS 3000   // No pulse encoder stall threshold while relay active (3s)

#endif // CONFIG_H
