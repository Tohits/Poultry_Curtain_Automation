#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. DEVICE IDENTIFICATION & DEFAULT AUTH
// ==========================================
#define DEVICE_ID           "POULTRY_001"

// Device JWT Token (Pre-generated for device POULTRY_001 signed by backend secret)
// Note: Can be set here before flashing OR configured via Wi-Fi Captive Portal (http://192.168.4.1)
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
#define DEFAULT_WS_HOST     "poultry-curtain-automation.onrender.com"
#define WS_PORT             443
#define WS_PATH             "/ws"
#define WS_USE_SSL          true

// SHA-1 Fingerprint of Render TLS Certificate (20 bytes array)
// Note: Render uses Google Trust Services / Let's Encrypt certificates.
// Update fingerprint if using certificate pinning, or rely on BearSSL Root CA handshake.
const uint8_t RENDER_SSL_FINGERPRINT[20] = {
    0x8F, 0x1E, 0x2A, 0x3B, 0x4C, 0x5D, 0x6E, 0x7F, 0x80, 0x91,
    0xA2, 0xB3, 0xC4, 0xD5, 0xE6, 0xF7, 0x08, 0x19, 0x2A, 0x3B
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
#define PIN_OPEN_LIMIT      13  // NodeMCU D7 (GPIO13) - Fully Open Limit Switch (NC, Internal Pullup)
#define PIN_CLOSE_LIMIT     16  // NodeMCU D0 (GPIO16) - Fully Closed Limit Switch (NC, External 10k Pullup)
                                // NOTE: GPIO16 does NOT support internal pullup on ESP8266!

// BOOT PIN ISOLATION NOTE:
// GPIO0 (D3) and GPIO2 (D4) MUST be HIGH during bootup for normal SPI Flash execution.
// Optocouplers or Active-HIGH pullup monitoring circuits ensure pins are held HIGH at bootup!
#define PIN_OVERLOAD_FAULT  2   // NodeMCU D4 (GPIO2)  - Thermal Overload Monitor (Optocoupled / Boot-Safe)
#define PIN_ESTOP           0   // NodeMCU D3 (GPIO0)  - Emergency Stop Monitor (Optocoupled / Boot-Safe)

// ==========================================
// 5. RELAY MODULE POLARITY & FAIL-SAFE LOGIC
// ==========================================
#define RELAY_ACTIVE_LOW    true

#define RELAY_STATE_ON   (RELAY_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_STATE_OFF  (RELAY_ACTIVE_LOW ? HIGH : LOW)

// FAIL-SAFE NORMALLY CLOSED (NC) SWITCH LOGIC:
// When NC switch is wired to GND with a pull-up:
// - Normal state (switch closed / unbroken wire): GPIO reads LOW.
// - Triggered state (limit hit / button pressed / BROKEN WIRE): GPIO reads HIGH!
// Result: Wire disconnection automatically causes a safe HIGH trigger state (Fail-Safe)!
#define LIMIT_SWITCH_TRIGGERED  HIGH
#define ESTOP_TRIGGERED         HIGH
#define OVERLOAD_TRIGGERED      HIGH

// ==========================================
// 6. ENCODER CALIBRATION & MATHEMATICAL DERIVATION
// ==========================================
// Mathematical Derivation of Total Calibrated Counts:
// Total Counts = (Encoder Physical PPR) * (Quadrature x4 Mode) * (Winch Drum Full Travel Revolutions)
// Example: 100 PPR * 4 * 5.0 Revolutions = 2000 total calibrated counts.
#define ENCODER_PPR                 100     // Physical disc pulses per revolution
#define ENCODER_QUAD_MULTIPLIER     4       // x4 Quadrature decoding (both channels RISING & FALLING)
#define WINCH_FULL_TRAVEL_REVS      5.0     // Total winch output drum revolutions for 100% travel

#define ENCODER_MIN_COUNT           0       // Fully Closed (0%)
#define ENCODER_MAX_COUNT           ((int32_t)(ENCODER_PPR * ENCODER_QUAD_MULTIPLIER * WINCH_FULL_TRAVEL_REVS)) // 2000 counts

#define POSITION_TOLERANCE          10      // Deadband stopping window (10 counts = ~0.5% margin)
#define MOTOR_OVERSHOOT_COMPENSATION 3      // Pulses de-energized early to compensate for mechanical inertia

#define ENCODER_DEBOUNCE_US         50      // 50us noise filter for motor contactor electrical spikes

// ==========================================
// 7. MOTOR TIMINGS & SAFETY PARAMETERS
// ==========================================
#define MOTOR_DEAD_TIME_MS      1000    // Interlock pause duration before direction change (ms)
#define MAX_MOTOR_RUN_TIME_MS   120000  // Continuous motor operation timeout limit (120s)
#define ENCODER_STALL_TIMEOUT_MS 3000   // No pulse encoder stall threshold while relay active (3s)

#endif // CONFIG_H
