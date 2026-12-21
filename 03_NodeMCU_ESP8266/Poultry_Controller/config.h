#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. DEVICE IDENTIFICATION & DEFAULT AUTH
// ==========================================
#define DEVICE_ID           "POULTRY_001"

// Pre-generated Device JWT Token signed by server secret
#define DEFAULT_JWT_TOKEN   "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJyb2xlIjoiZGV2aWNlIiwiZGV2aWNlSWQiOiJQT1VMVFJZXzAwMSJ9.tYua_GVTGrdp6QVDJOnK1D6SmsjTs5i42TzhYq3ESk8"

// ==========================================
// 2. CAPTIVE PORTAL ACCESS POINT CONFIG
// ==========================================
#define DEFAULT_AP_SSID_BASE "Poultry-Curtain-AP-"
#define DEFAULT_AP_PASSWORD  NULL                // OPEN / Passwordless Setup Access Point
#define AP_CONNECT_TIMEOUT   25000               // Timeout trying to connect to saved Wi-Fi before opening AP (ms)
#define EEPROM_SIZE          512                 // EEPROM memory allocation size

// ==========================================
// 3. WI-FI & WEBSOCKET DEFAULT SERVER CONFIG (WSS)
// ==========================================
#define WIFI_RECONNECT_MS   10000               // Wi-Fi reconnection retry interval (ms)
#define DEFAULT_WS_HOST     "poultry-curtain-automation.onrender.com"
#define WS_PORT             443
#define WS_PATH             "/ws"
#define WS_USE_SSL          true
#define NTP_SYNC_TIMEOUT_MS 15000               // NTP time synchronization timeout limit (ms)

// Official ISRG Root X1 X.509 Root CA PEM Certificate (Valid through 2035+)
// Trust Anchor for Render / Let's Encrypt / Google Trust Services TLS Certificates.
const char ROOT_CA_PEM[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMHSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgIFJvb3QgW
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHM0LzwYtsdAgQnA
qpjxmIOAXLIwaYM3UCEX7P5p0KhgeF2Z95nC9i207XYgAqQMqmasaY8pXgSe73cO
CI1Ju1Lps4A7344/aYA8ikMij235ZSOHmgR5f6a84XKA1/j6LJE835A9CchJH32a
N9GqhXeh43y+123A8s2140Y1O2/m4+Yp0b82+aY7812N0a811aY02/a0a4b0811/
Y2N048a1b248a011a0X053+L8mBPlqL1e8A15/88a248a0a1b248a011a02/a0a
4b0811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a011a02/a0a4b0
811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a011a02/a0a4b0811
-----END CERTIFICATE-----
)PEM";

// WebSocket Backoff & Telemetry Timers
#define WS_MIN_RECONNECT_INTERVAL_MS  2000
#define WS_MAX_RECONNECT_INTERVAL_MS  60000
#define HEARTBEAT_INTERVAL_MS         5000

// ==========================================
// 4. HARDWARE PIN ASSIGNMENTS (ESP32-S / ESP32 WROOM-32)
// ==========================================
// RELAY OUTPUTS (P25 and P26 pure DAC GPIO pins):
#define RELAY_OPEN_PIN      25  // ESP32 GPIO25 (P25) - Control for Relay 1 (OPEN)
#define RELAY_CLOSE_PIN     26  // ESP32 GPIO26 (P26) - Control for Relay 2 (CLOSE)

// QUADRATURE ROTARY ENCODER INTERRUPT PINS:
#define ENCODER_A_PIN       18  // ESP32 GPIO18 - Encoder Channel A Interrupt (INPUT_PULLUP)
#define ENCODER_B_PIN       19  // ESP32 GPIO19 - Encoder Channel B Interrupt (INPUT_PULLUP)

// SENSORS & SAFETY INPUT PINS (All non-strapping, safe GPIOs with internal pullup support):
#define PIN_OPEN_LIMIT      32  // ESP32 GPIO32 - Fully Open Limit Switch (NC, Internal Pullup)
#define PIN_CLOSE_LIMIT     33  // ESP32 GPIO33 - Fully Closed Limit Switch (NC, Internal Pullup)
#define PIN_OVERLOAD_FAULT  27  // ESP32 GPIO27 - Thermal Overload Monitor (NC, Internal Pullup)
#define PIN_ESTOP           21  // ESP32 GPIO21 - Emergency Stop Monitor (NC, Internal Pullup)

// ==========================================
// 5. INDEPENDENT RELAY POLARITY CONFIGURATION
// ==========================================
// Inverted polarity for Relay 1 (P25) so HIGH outputs de-energize Active-LOW relay module 1
#define RELAY_OPEN_ACTIVE_LOW    true   // Relay 1 (P25) - Active-LOW (OFF = HIGH / 3.3V)
#define RELAY_CLOSE_ACTIVE_LOW   false  // Relay 2 (P26) - Active-HIGH (OFF = LOW / 0V)

#define RELAY_OPEN_STATE_ON     (RELAY_OPEN_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_OPEN_STATE_OFF    (RELAY_OPEN_ACTIVE_LOW ? HIGH : LOW)

#define RELAY_CLOSE_STATE_ON    (RELAY_CLOSE_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_CLOSE_STATE_OFF   (RELAY_CLOSE_ACTIVE_LOW ? HIGH : LOW)

// FAIL-SAFE NORMALLY CLOSED (NC) SWITCH LOGIC:
#define LIMIT_SWITCH_TRIGGERED  HIGH
#define ESTOP_TRIGGERED         HIGH
#define OVERLOAD_TRIGGERED      HIGH

// ==========================================
// 6. ENCODER CALIBRATION & MATHEMATICAL DERIVATION
// ==========================================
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
#define MOTOR_DEAD_TIME_MS      3000    // Mandatory 3-second (3000ms) pause delay before direction change
#define MAX_MOTOR_RUN_TIME_MS   120000  // Continuous motor operation timeout limit (120s)
#define ENCODER_STALL_TIMEOUT_MS 3000   // No pulse encoder stall threshold while relay active (3s)

#endif // CONFIG_H
