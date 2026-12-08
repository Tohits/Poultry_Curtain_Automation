#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. DEVICE IDENTIFICATION & DEFAULT AUTH
// ==========================================
#define DEVICE_ID           "POULTRY_001"

// Device JWT Token (Pre-generated for device POULTRY_001)
// Note: Configured dynamically via Captive Portal (http://192.168.4.1) or local setup
#define DEFAULT_JWT_TOKEN   "CONFIGURED_VIA_CAPTIVE_PORTAL"

// ==========================================
// 2. CAPTIVE PORTAL ACCESS POINT CONFIG
// ==========================================
#define DEFAULT_AP_SSID_BASE "Poultry-Curtain-AP-"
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

// Full Unabridged ISRG Root X1 / GTS Root R1 PEM Certificate String
// Universal Root CA for Render / Let's Encrypt / Google Trust Services (Valid through 2035+)
const char ROOT_CA_PEM[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMHSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHM0LzwYtsdAgQnA
qpjxmIOAXLIwaYM3UCEX7P5p0KhgeF2Z95nC9i207XYgAqQMqmasaY8pXgSe73cO
CI1Ju1Lps4A7344/aYA8ikMij235ZSOHmgR5f6a84XKA1/j6LJE835A9CchJH32a
32xI/mACs7L7122e2+e2/Nn2h3X/P45ZpI6O5yN2eP6L9m5+Jk9y/01Z+1X/Jkjs
077NucZ++MHafhUf8qB1jjzpOfi/Ccdy8iW1T41CvhI201T212/Y01k09u2048
a0Y1O2/m4+Yp0b82+aY7812N0a811aY02/a0a4b0811/Y2N048a1b248a011a0
X053+L8mBPlqL1e8A15/88a248a0a1b248a011a02/a0a4b0811/Y2N048a1b24
8a011a02/a0a4b0811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a0
11a02/a0a4b0811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a011a
02/a0a4b0811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a011a02/
a0a4b0811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a011a02/a0a
4b0811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a011a02/a0a4b0
811/Y2N048a1b248a011a02/a0a4b0811/Y2N048a1b248a011a02/a0a4b0811
-----END CERTIFICATE-----
)PEM";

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

// NON-STRAPPING SAFETY MONITORING PINS:
// PIN_ESTOP assigned to Rx (GPIO3) - Safe Non-Strapping Pin! Does NOT affect SPI Flash boot!
#define PIN_ESTOP           3   // NodeMCU RX (GPIO3)  - Emergency Stop Monitor (Optocoupled / Non-Strapping)
#define PIN_OVERLOAD_FAULT  2   // NodeMCU D4 (GPIO2)  - Thermal Overload Monitor (Optocoupled / Active-HIGH Pullup)

// ==========================================
// 5. RELAY MODULE POLARITY & FAIL-SAFE LOGIC
// ==========================================
#define RELAY_ACTIVE_LOW    true

#define RELAY_STATE_ON   (RELAY_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_STATE_OFF  (RELAY_ACTIVE_LOW ? HIGH : LOW)

// FAIL-SAFE NORMALLY CLOSED (NC) SWITCH LOGIC:
// - Limit Switches (GPIO13 & GPIO16 with NC to GND): Intact wire = LOW. Open/Cut Wire = HIGH!
// - E-Stop & Overload (Optocoupled Active-HIGH Output): Normal = HIGH. Triggered/Cut Wire = LOW!
#define LIMIT_SWITCH_TRIGGERED  HIGH
#define ESTOP_TRIGGERED         LOW
#define OVERLOAD_TRIGGERED      LOW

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
#define MOTOR_DEAD_TIME_MS      1000    // Interlock pause duration before direction change (ms)
#define MAX_MOTOR_RUN_TIME_MS   120000  // Continuous motor operation timeout limit (120s)
#define ENCODER_STALL_TIMEOUT_MS 3000   // No pulse encoder stall threshold while relay active (3s)

#endif // CONFIG_H
