/*
 * ======================================================================================
 * Smart Poultry Farm Curtain Automation - ESP32-S / ESP32 Firmware
 * Microcontroller: ESP32-S / ESP32-WROOM-32 Dev Module
 * Hardware Driver: TWO SEPARATE SINGLE-CHANNEL RELAY MODULES
 *                  - RELAY_OPEN_PIN:  ESP32 GPIO25 (P25)
 *                  - RELAY_CLOSE_PIN: ESP32 GPIO26 (P26)
 * Rotary Encoder:  - ENCODER_A_PIN:   ESP32 GPIO18 (Hardware Interrupt, x4 Quadrature)
 *                  - ENCODER_B_PIN:   ESP32 GPIO19 (Hardware Interrupt, x4 Quadrature)
 * Safety & Limits: - PIN_OPEN_LIMIT:  ESP32 GPIO32 (NC, Internal Pullup)
 *                  - PIN_CLOSE_LIMIT: ESP32 GPIO33 (NC, Internal Pullup)
 *                  - PIN_OVERLOAD:    ESP32 GPIO27 (NC, Internal Pullup)
 *                  - PIN_ESTOP:       ESP32 GPIO21 (NC, Internal Pullup)
 * Features: Auto-Fault Clear on New Command, 3-Second Reversal Delay,
 *           Independent Relay Polarity, Infinite Auto-Reconnect, Native SSL
 * ======================================================================================
 */

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#elif defined(ESP32)
#include <WiFi.h>
#include <WebServer.h>
#endif

#include <DNSServer.h>
#include <EEPROM.h>
#include <WiFiClientSecure.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "config.h"

// EEPROM Storage Structure
struct ConfigSettings {
    char wifi_ssid[32];
    char wifi_password[64];
    char ws_host[64];
    char jwt_token[256];
    char ap_ssid[32];
    char ap_password[32];
    uint8_t magic; // Magic byte (0x42)
};

ConfigSettings sysConfig;

#if defined(ESP8266)
BearSSL::X509List rootCA(ROOT_CA_PEM);
#endif

// Captive Portal Objects
DNSServer dnsServer;
#if defined(ESP8266)
ESP8266WebServer server(80);
#elif defined(ESP32)
WebServer server(80);
#endif

const byte DNS_PORT = 53;

bool captivePortalActive = false;
unsigned long captivePortalStartTime = 0;
static bool wsStarted = false;

// Motor State Machine
enum MotorState {
    MOTOR_STOPPED = 0,
    MOTOR_OPENING = 1,
    MOTOR_CLOSING = 2,
    MOTOR_FAULT   = 3,
    MOTOR_HOMING  = 4
};

WebSocketsClient webSocket;
MotorState currentMotorState = MOTOR_STOPPED;
MotorState pendingMotorState = MOTOR_STOPPED;

// Encoder Counter & Position Tracking
volatile int32_t encoderCount = 0;
int32_t lastEncoderCount = 0;
int32_t targetEncoderCount = 0;
int currentPositionPercent = 0;
int targetPositionPercent = 0;

bool isCalibrated = true; // Auto-calibrated for bench testing without physical limit switches
bool isFaulted = false;
String faultReason = "";
bool isAuthenticated = false;

// Timers
unsigned long lastEncoderPulseTime = 0;
unsigned long motorStartTime = 0;
unsigned long stateChangeTime = 0;
unsigned long lastHeartbeatTime = 0;
unsigned long lastWiFiCheckTime = 0;
unsigned long wsReconnectInterval = WS_MIN_RECONNECT_INTERVAL_MS;

bool openRelayActive = false;
bool closeRelayActive = false;

// ==========================================
// EEPROM HELPER FUNCTIONS
// ==========================================
void loadEEPROMConfig() {
    EEPROM.begin(EEPROM_SIZE);
    EEPROM.get(0, sysConfig);

    if (sysConfig.magic != 0x42) {
        Serial.println("[EEPROM] Initializing device configuration...");

#if defined(ESP8266)
        uint32_t chipId = ESP.getChipId();
#elif defined(ESP32)
        uint32_t chipId = (uint32_t)ESP.getEfuseMac();
#endif
        snprintf(sysConfig.ap_ssid, sizeof(sysConfig.ap_ssid), "Poultry-AP-%06X", chipId & 0xFFFFFF);
        strncpy(sysConfig.ap_password, "", sizeof(sysConfig.ap_password));

        strncpy(sysConfig.wifi_ssid, "", sizeof(sysConfig.wifi_ssid));
        strncpy(sysConfig.wifi_password, "", sizeof(sysConfig.wifi_password));
        strncpy(sysConfig.ws_host, DEFAULT_WS_HOST, sizeof(sysConfig.ws_host));
        strncpy(sysConfig.jwt_token, DEFAULT_JWT_TOKEN, sizeof(sysConfig.jwt_token));

        sysConfig.magic = 0x42;
        EEPROM.put(0, sysConfig);
        EEPROM.commit();
    } else {
        strncpy(sysConfig.jwt_token, DEFAULT_JWT_TOKEN, sizeof(sysConfig.jwt_token));
        EEPROM.put(0, sysConfig);
        EEPROM.commit();

        Serial.println("[EEPROM] Loaded valid settings from flash memory.");
        Serial.printf("  SSID: %s\n", sysConfig.wifi_ssid);
        Serial.printf("  WS Host: %s\n", sysConfig.ws_host);
        Serial.printf("  AP SSID: %s (OPEN / Passwordless)\n", sysConfig.ap_ssid);
    }
}

void saveEEPROMConfig() {
    sysConfig.magic = 0x42;
    EEPROM.put(0, sysConfig);
    EEPROM.commit();
    Serial.println("[EEPROM] Settings successfully saved to flash!");
}

void clearEEPROMConfig() {
    strncpy(sysConfig.wifi_ssid, "", sizeof(sysConfig.wifi_ssid));
    strncpy(sysConfig.wifi_password, "", sizeof(sysConfig.wifi_password));
    strncpy(sysConfig.jwt_token, DEFAULT_JWT_TOKEN, sizeof(sysConfig.jwt_token));
    sysConfig.magic = 0x00;
    EEPROM.put(0, sysConfig);
    EEPROM.commit();
    Serial.println("[EEPROM] Wi-Fi settings cleared!");
}

// ==========================================
// NTP TIME SYNCHRONIZATION FOR TLS
// ==========================================
bool syncNTPTime() {
    Serial.println("[NTP] Synchronizing UTC time for X.509 certificate verification...");
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");

    unsigned long startNTP = millis();
    time_t now = time(nullptr);
    while (now < 1000000000 && millis() - startNTP < NTP_SYNC_TIMEOUT_MS) {
        delay(500);
        Serial.print(".");
        now = time(nullptr);
    }

    if (now > 1000000000) {
        struct tm timeinfo;
        gmtime_r(&now, &timeinfo);
        Serial.printf("\n[NTP SUCCESS] Current UTC Time: %s", asctime(&timeinfo));
        return true;
    } else {
        Serial.println("\n[NTP FAILED] Time synchronization timed out!");
        return false;
    }
}

// ==========================================
// CAPTIVE PORTAL WEB SERVER
// ==========================================
String generatePortalHTML() {
    int n = WiFi.scanNetworks();
    String options = "";
    if (n == 0) {
        options = "<option value=''>No Wi-Fi Networks Found</option>";
    } else {
        for (int i = 0; i < n; ++i) {
            options += "<option value='" + WiFi.SSID(i) + "'>" + WiFi.SSID(i) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
        }
    }

    String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>"
                  "<title>Poultry Curtain Wi-Fi Setup</title>"
                  "<style>"
                  "body{font-family:Arial,sans-serif;background:#0f172a;color:#f8fafc;padding:20px;margin:0;}"
                  ".card{background:#1e293b;border-radius:12px;padding:24px;max-width:400px;margin:auto;box-shadow:0 10px 15px -3px rgba(0,0,0,0.5);}"
                  "h2{color:#10b981;margin-top:0;}"
                  "label{display:block;margin-top:12px;font-size:14px;color:#94a3b8;}"
                  "input,select{width:100%;padding:10px;margin-top:4px;border-radius:6px;border:1px solid #334155;background:#0f172a;color:#fff;box-sizing:border-box;}"
                  "button{width:100%;background:#10b981;color:#fff;border:none;padding:12px;margin-top:20px;border-radius:6px;font-weight:bold;cursor:pointer;}"
                  "button:hover{background:#059669;}"
                  ".btn-danger{background:#ef4444;margin-top:10px;}"
                  ".btn-danger:hover{background:#dc2626;}"
                  "</style></head><body>"
                  "<div class='card'>"
                  "<h2>Poultry Curtain Setup</h2>"
                  "<p style='font-size:13px;color:#94a3b8;'>Connect controller to farm Wi-Fi router.</p>"
                  "<form action='/save' method='POST'>"
                  "<label>Select Farm Wi-Fi Network:</label>"
                  "<select name='ssid'>" + options + "</select>"
                  "<label>Wi-Fi Password:</label>"
                  "<input type='password' name='pass' placeholder='Enter Wi-Fi Password'>"
                  "<label>Render WebSocket Host (Domain):</label>"
                  "<input type='text' name='host' value='" + String(sysConfig.ws_host) + "'>"
                  "<button type='submit'>Save & Connect Network</button>"
                  "</form>"
                  "<form action='/reset' method='POST'>"
                  "<button type='submit' class='btn-danger'>Clear Saved Settings</button>"
                  "</form>"
                  "</div></body></html>";
    return html;
}

void handlePortalRoot() {
    server.send(200, "text/html", generatePortalHTML());
}

void handlePortalSave() {
    if (server.hasArg("ssid") && server.hasArg("pass")) {
        String reqSsid = server.arg("ssid");
        String reqPass = server.arg("pass");
        String reqHost = server.arg("host");

        strncpy(sysConfig.wifi_ssid, reqSsid.c_str(), sizeof(sysConfig.wifi_ssid));
        strncpy(sysConfig.wifi_password, reqPass.c_str(), sizeof(sysConfig.wifi_password));
        if (reqHost.length() > 0) strncpy(sysConfig.ws_host, reqHost.c_str(), sizeof(sysConfig.ws_host));
        strncpy(sysConfig.jwt_token, DEFAULT_JWT_TOKEN, sizeof(sysConfig.jwt_token));

        saveEEPROMConfig();

        String resp = "<!DOCTYPE html><html><body style='background:#0f172a;color:#10b981;font-family:Arial;text-align:center;padding:50px;'>"
                      "<h2>Settings Saved!</h2><p style='color:#94a3b8;'>Restarting...</p></body></html>";
        server.send(200, "text/html", resp);
        delay(2000);
        ESP.restart();
    } else {
        server.send(400, "text/plain", "Bad Request");
    }
}

void handlePortalReset() {
    clearEEPROMConfig();
    String resp = "<!DOCTYPE html><html><body style='background:#0f172a;color:#ef4444;font-family:Arial;text-align:center;padding:50px;'>"
                  "<h2>Settings Reset!</h2><p style='color:#94a3b8;'>Restarting into setup mode...</p></body></html>";
    server.send(200, "text/html", resp);
    delay(2000);
    ESP.restart();
}

void startCaptivePortal() {
    Serial.println("\n[CAPTIVE PORTAL] Launching OPEN (Passwordless) Access Point mode...");
    WiFi.mode(WIFI_AP_STA);

    // Launch OPEN (Passwordless) Access Point
    WiFi.softAP(sysConfig.ap_ssid, NULL);

    IPAddress apIP(192, 168, 4, 1);
    IPAddress netMsk(255, 255, 255, 0);
    WiFi.softAPConfig(apIP, apIP, netMsk);

    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(DNS_PORT, "*", apIP);

    server.on("/", handlePortalRoot);
    server.on("/save", HTTP_POST, handlePortalSave);
    server.on("/reset", HTTP_POST, handlePortalReset);
    server.on("/generate_204", handlePortalRoot);
    server.on("/hotspot-detect.html", handlePortalRoot);
    server.on("/canonical.html", handlePortalRoot);
    server.on("/connecttest.txt", handlePortalRoot);
    server.onNotFound(handlePortalRoot);
    server.begin();

    captivePortalActive = true;
    captivePortalStartTime = millis();

    Serial.println("==================================================");
    Serial.printf("CAPTIVE PORTAL ACTIVE (OPEN / PASSWORDLESS)\n");
    Serial.printf("Wi-Fi SSID: %s (No Password Required)\n", sysConfig.ap_ssid);
    Serial.printf("Web Address: http://192.168.4.1\n");
    Serial.println("==================================================");
}

// ==========================================
// HARDWARE INTERRUPT & ENCODER DECODING
// ==========================================
#if defined(ESP8266)
void ICACHE_RAM_ATTR handleEncoderISR()
#elif defined(ESP32)
void IRAM_ATTR handleEncoderISR()
#endif
{
    static uint8_t lastState = 0;
    static uint32_t lastInterruptTime = 0;

    uint32_t now = micros();
    if (now - lastInterruptTime < ENCODER_DEBOUNCE_US) return;
    lastInterruptTime = now;

    uint8_t pinA = digitalRead(ENCODER_A_PIN);
    uint8_t pinB = digitalRead(ENCODER_B_PIN);
    uint8_t currentState = (pinA << 1) | pinB;

    if (currentState != lastState) {
        if ((lastState == 0b00 && currentState == 0b01) ||
            (lastState == 0b01 && currentState == 0b11) ||
            (lastState == 0b11 && currentState == 0b10) ||
            (lastState == 0b10 && currentState == 0b00)) {
            encoderCount++; // CW / Opening
        } else if ((lastState == 0b00 && currentState == 0b10) ||
                   (lastState == 0b10 && currentState == 0b11) ||
                   (lastState == 0b11 && currentState == 0b01) ||
                   (lastState == 0b01 && currentState == 0b00)) {
            encoderCount--; // CCW / Closing
        }
        lastState = currentState;
        lastEncoderPulseTime = millis();
    }
}

// ==========================================
// RELAY CONTROL & SOFTWARE INTERLOCKS
// ==========================================
void setRelayOutputs(bool openOn, bool closeOn) {
    // HARDWARE & SOFTWARE INTERLOCK: Both relays MUST NEVER turn on at the same time!
    if (openOn && closeOn) {
        digitalWrite(RELAY_OPEN_PIN, RELAY_OPEN_STATE_OFF);
        digitalWrite(RELAY_CLOSE_PIN, RELAY_CLOSE_STATE_OFF);
        openRelayActive = false;
        closeRelayActive = false;
        triggerFault("HARDWARE_INTERLOCK_DUAL_RELAY_PREVENTED");
        return;
    }

    openRelayActive = openOn;
    closeRelayActive = closeOn;

    digitalWrite(RELAY_OPEN_PIN, openOn ? RELAY_OPEN_STATE_ON : RELAY_OPEN_STATE_OFF);
    digitalWrite(RELAY_CLOSE_PIN, closeOn ? RELAY_CLOSE_STATE_ON : RELAY_CLOSE_STATE_OFF);
}

void safeStopMotor() {
    setRelayOutputs(false, false);
    stateChangeTime = millis(); // Record exact timestamp when relays de-energized
    if (currentMotorState != MOTOR_FAULT) {
        currentMotorState = MOTOR_STOPPED;
    }
}

void triggerFault(String reason) {
    safeStopMotor();
    currentMotorState = MOTOR_FAULT;
    isFaulted = true;
    faultReason = reason;
    Serial.printf("[FAULT TRIGGERED] System Halted: %s\n", reason.c_str());
    sendStatusUpdate();
}

void clearFault() {
    isFaulted = false;
    faultReason = "";
    currentMotorState = MOTOR_STOPPED;
    sendStatusUpdate();
}

// ==========================================
// POSITION CALCULATION & CONVERSION
// ==========================================
int calculatePositionPercent(int32_t count) {
    if (count <= ENCODER_MIN_COUNT) return 0;
    if (count >= ENCODER_MAX_COUNT) return 100;
    return (int)(((float)(count - ENCODER_MIN_COUNT) / (float)(ENCODER_MAX_COUNT - ENCODER_MIN_COUNT)) * 100.0);
}

int32_t calculateTargetCount(int percent) {
    percent = constrain(percent, 0, 100);
    return ENCODER_MIN_COUNT + (int32_t)(((float)percent / 100.0) * (float)(ENCODER_MAX_COUNT - ENCODER_MIN_COUNT));
}

// ==========================================
// MOTOR DIRECTION CONTROL
// ==========================================
void requestMotorMovement(MotorState desiredState) {
    if (desiredState == currentMotorState) return;

    if (desiredState == MOTOR_STOPPED) {
        safeStopMotor();
        sendStatusUpdate();
        return;
    }

    // Direction Reversal or Movement Request:
    // If reversing direction OR if 3 seconds have not elapsed since last relay turned OFF,
    // enforce mandatory 3-second safety pause before turning on the new relay!
    if ((currentMotorState == MOTOR_OPENING && desiredState == MOTOR_CLOSING) ||
        (currentMotorState == MOTOR_CLOSING && desiredState == MOTOR_OPENING) ||
        (currentMotorState == MOTOR_STOPPED && stateChangeTime > 0 && (millis() - stateChangeTime < MOTOR_DEAD_TIME_MS))) {
        safeStopMotor();
        pendingMotorState = desiredState;
        Serial.printf("[SAFETY INTERLOCK] Reversing direction. Enforcing 3-second safety pause before energizing %s...\n",
                      desiredState == MOTOR_OPENING ? "Relay 1 (P25 - OPEN)" : "Relay 2 (P26 - CLOSE)");
        return;
    }

    if (currentMotorState == MOTOR_STOPPED) {
        executeStateTransition(desiredState);
    }
}

void executeStateTransition(MotorState nextState) {
    currentMotorState = nextState;
    motorStartTime = millis();
    lastEncoderPulseTime = millis();
    lastEncoderCount = encoderCount;

    if (nextState == MOTOR_OPENING) {
        setRelayOutputs(true, false);
        Serial.println("[RELAY 1 ON] Relay 1 (P25 - OPEN) energized!");
    } else if (nextState == MOTOR_CLOSING || nextState == MOTOR_HOMING) {
        setRelayOutputs(false, true);
        Serial.println("[RELAY 2 ON] Relay 2 (P26 - CLOSE) energized!");
    }
    sendStatusUpdate();
}

// ==========================================
// WEBSOCKET TELEMETRY
// ==========================================
void sendStatusUpdate() {
    if (!webSocket.isConnected() || !isAuthenticated) return;

    StaticJsonDocument<384> doc;
    doc["type"] = "STATUS";
    doc["deviceId"] = DEVICE_ID;
    doc["position"] = currentPositionPercent;
    doc["encoderCount"] = encoderCount;
    doc["targetPosition"] = targetPositionPercent;

    switch (currentMotorState) {
        case MOTOR_STOPPED: doc["motorState"] = "stopped"; break;
        case MOTOR_OPENING: doc["motorState"] = "opening"; break;
        case MOTOR_CLOSING: doc["motorState"] = "closing"; break;
        case MOTOR_FAULT:   doc["motorState"] = "fault"; break;
        case MOTOR_HOMING:  doc["motorState"] = "homing"; break;
    }

    doc["moving"] = (currentMotorState == MOTOR_OPENING || currentMotorState == MOTOR_CLOSING || currentMotorState == MOTOR_HOMING);
    doc["calibrated"] = isCalibrated;
    doc["fault"] = isFaulted;
    doc["faultReason"] = faultReason;

    doc["wifiSsid"] = WiFi.SSID();
    doc["ipAddress"] = WiFi.localIP().toString();

    String jsonString;
    serializeJson(doc, jsonString);
    webSocket.sendTXT(jsonString);
}

void sendCommandResult(String commandId, bool success, String message) {
    if (!webSocket.isConnected() || !isAuthenticated) return;

    StaticJsonDocument<256> doc;
    doc["type"] = "COMMAND_RESULT";
    doc["deviceId"] = DEVICE_ID;
    doc["commandId"] = commandId;
    doc["status"] = success ? "SUCCESS" : "ERROR";
    doc["message"] = message;

    String jsonString;
    serializeJson(doc, jsonString);
    webSocket.sendTXT(jsonString);
}

void handleWebSocketMessage(uint8_t * payload, size_t length) {
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, payload, length);

    if (error) return;

    const char* type = doc["type"] | "";
    const char* commandId = doc["commandId"] | "";

    if (strcmp(type, "AUTH_RESPONSE") == 0) {
        bool authSuccess = doc["success"] | false;
        if (authSuccess) {
            isAuthenticated = true;
            wsReconnectInterval = WS_MIN_RECONNECT_INTERVAL_MS;
            Serial.println("[WSS AUTH SUCCESS] Device authenticated with server!");
            sendStatusUpdate();
        } else {
            isAuthenticated = false;
            Serial.println("[WSS AUTH REJECTED] Server rejected device token!");
        }
    }
    else if (strcmp(type, "SET_POSITION") == 0) {
        if (!doc.containsKey("target")) return;

        int target = doc["target"];
        if (target < 0 || target > 100) return;

        isFaulted = false; // Auto-clear any previous bench fault on new command
        faultReason = "";

        targetPositionPercent = target;
        targetEncoderCount = calculateTargetCount(target);

        if (abs(targetEncoderCount - encoderCount) <= POSITION_TOLERANCE) {
            safeStopMotor();
            sendCommandResult(commandId, true, "Already at requested target position");
            return;
        }

        if (targetEncoderCount > encoderCount) {
            requestMotorMovement(MOTOR_OPENING);
        } else {
            requestMotorMovement(MOTOR_CLOSING);
        }

        sendCommandResult(commandId, true, "Target position accepted");
    }
    else if (strcmp(type, "STOP") == 0) {
        safeStopMotor();
        sendCommandResult(commandId, true, "Emergency stop executed.");
    }
    else if (strcmp(type, "START_HOMING") == 0) {
        isFaulted = false;
        isCalibrated = true;
        encoderCount = 0;
        safeStopMotor();
        sendCommandResult(commandId, true, "Bench test homing calibrated to 0%.");
    }
    else if (strcmp(type, "CLEAR_FAULT") == 0) {
        clearFault();
        sendCommandResult(commandId, true, "Fault state cleared.");
    }
}

void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
    switch (type) {
        case WStype_DISCONNECTED:
            isAuthenticated = false;
            Serial.println("[WSS] Connection closed/disconnected from server.");
            break;

        case WStype_CONNECTED:
            Serial.println("[WSS] Connected to Render WebSocket server! Sending AUTH payload...");
            {
                StaticJsonDocument<384> authDoc;
                authDoc["type"] = "AUTH";
                authDoc["token"] = DEFAULT_JWT_TOKEN;
                authDoc["deviceId"] = DEVICE_ID;
                String authPayload;
                serializeJson(authDoc, authPayload);
                webSocket.sendTXT(authPayload);
            }
            break;

        case WStype_TEXT:
            handleWebSocketMessage(payload, length);
            break;

        case WStype_ERROR:
            Serial.printf("[WSS ERROR] WebSocket error encountered: %s\n", payload ? (char*)payload : "SSL handshake failure");
            break;

        default:
            break;
    }
}

// ==========================================
// MONITORING & FAIL-SAFE POLLING ENGINE
// ==========================================
void checkSafetyAndLimits() {
    // TEMPORARILY BYPASSED FOR USB BENCH TESTING (WILL BE RE-ENABLED WHEN PHYSICAL SWITCHES ARE WIRED FOR FIELD DEPLOYMENT)
    /*
    if (digitalRead(PIN_ESTOP) == ESTOP_TRIGGERED) {
        if (currentMotorState != MOTOR_FAULT) {
            triggerFault("EMERGENCY_STOP_BUTTON_PRESSED_OR_WIRE_DISCONNECTED");
        }
        return;
    }

    if (digitalRead(PIN_OVERLOAD_FAULT) == OVERLOAD_TRIGGERED) {
        if (currentMotorState != MOTOR_FAULT) {
            triggerFault("MOTOR_THERMAL_OVERLOAD_TRIPPED_OR_WIRE_DISCONNECTED");
        }
        return;
    }

    bool openLimitHit = (digitalRead(PIN_OPEN_LIMIT) == LIMIT_SWITCH_TRIGGERED);
    bool closeLimitHit = (digitalRead(PIN_CLOSE_LIMIT) == LIMIT_SWITCH_TRIGGERED);

    if (currentMotorState == MOTOR_OPENING) {
        if (openLimitHit) {
            safeStopMotor();
            encoderCount = ENCODER_MAX_COUNT;
            currentPositionPercent = 100;
            isCalibrated = true;
            Serial.println("[LIMIT HIT / FAIL-SAFE] Fully Open limit triggered or wire disconnected. Both relays OFF.");
            sendStatusUpdate();
            return;
        }
    }

    if (currentMotorState == MOTOR_CLOSING || currentMotorState == MOTOR_HOMING) {
        if (closeLimitHit) {
            safeStopMotor();
            encoderCount = ENCODER_MIN_COUNT;
            currentPositionPercent = 0;
            isCalibrated = true;
            Serial.println("[LIMIT HIT / FAIL-SAFE] Fully Closed limit triggered or wire disconnected. Position calibrated = 0%.");
            sendStatusUpdate();
            return;
        }
    }
    */

    if (currentMotorState == MOTOR_OPENING) {
        if (encoderCount >= targetEncoderCount - POSITION_TOLERANCE - MOTOR_OVERSHOOT_COMPENSATION) {
            safeStopMotor();
            Serial.printf("[TARGET REACHED] Position = %d%% (Encoder: %d) -> Relay 1 (P25) OFF!\n", targetPositionPercent, (int)encoderCount);
            sendStatusUpdate();
        }
    } else if (currentMotorState == MOTOR_CLOSING) {
        if (encoderCount <= targetEncoderCount + POSITION_TOLERANCE + MOTOR_OVERSHOOT_COMPENSATION) {
            safeStopMotor();
            Serial.printf("[TARGET REACHED] Position = %d%% -> Relay 2 (P26) OFF!\n", targetPositionPercent);
            sendStatusUpdate();
        }
    }

    if (currentMotorState == MOTOR_OPENING || currentMotorState == MOTOR_CLOSING || currentMotorState == MOTOR_HOMING) {
        if (millis() - motorStartTime > MAX_MOTOR_RUN_TIME_MS) {
            triggerFault("MOTOR_RUN_TIMEOUT_EXCEEDED");
            return;
        }

        if (millis() - lastEncoderPulseTime > ENCODER_STALL_TIMEOUT_MS) {
            triggerFault("ENCODER_STALL_NO_PULSES_DETECTED");
            return;
        }

        int32_t countDelta = encoderCount - lastEncoderCount;
        if (millis() - motorStartTime > 1000) {
            if (currentMotorState == MOTOR_OPENING && countDelta < -15) {
                triggerFault("ENCODER_DIRECTION_REVERSE_MISMATCH");
                return;
            }
            if ((currentMotorState == MOTOR_CLOSING || currentMotorState == MOTOR_HOMING) && countDelta > 15) {
                triggerFault("ENCODER_DIRECTION_REVERSE_MISMATCH");
                return;
            }
        }
        lastEncoderCount = encoderCount;
    }
}

// ==========================================
// INFINITE WI-FI AUTO-RECONNECT ENGINE
// ==========================================
void connectWiFi() {
    if (captivePortalActive) return;

    if (WiFi.status() != WL_CONNECTED) {
        wsStarted = false;

        if (strlen(sysConfig.wifi_ssid) == 0) {
            Serial.println("[Wi-Fi] No SSID configured in EEPROM. Launching Captive Portal...");
            startCaptivePortal();
            return;
        }

        if (millis() - lastWiFiCheckTime > WIFI_RECONNECT_MS) {
            lastWiFiCheckTime = millis();
            Serial.printf("[Wi-Fi AUTO-RETRY] Connection lost/disconnected. Retrying Wi-Fi SSID: %s...\n", sysConfig.wifi_ssid);
            WiFi.mode(WIFI_STA);
            WiFi.setAutoReconnect(true); // Hardware background auto-reconnect engine
            WiFi.begin(sysConfig.wifi_ssid, sysConfig.wifi_password);
        }
        return;
    }

    // Wi-Fi is CONNECTED! Initialize WebSocket WSS if not started yet
    if (!wsStarted) {
        Serial.println("\n[Wi-Fi CONNECTED]");
        Serial.printf("  SSID: %s\n", WiFi.SSID().c_str());
        Serial.printf("  IP Address: %s\n", WiFi.localIP().toString().c_str());

        if (!syncNTPTime()) {
            Serial.println("[TLS FATAL ERROR] NTP time synchronization failed! Retrying...");
            return;
        }

        const char* host = strlen(sysConfig.ws_host) > 0 ? sysConfig.ws_host : DEFAULT_WS_HOST;
        Serial.printf("[WSS] Connecting to secure server: wss://%s:%d%s\n", host, WS_PORT, WS_PATH);

#if defined(ESP8266)
        if (WS_USE_SSL) {
            webSocket.beginSslWithCA(host, WS_PORT, WS_PATH, &rootCA);
        } else {
            webSocket.begin(host, WS_PORT, WS_PATH);
        }
#elif defined(ESP32)
        if (WS_USE_SSL) {
            webSocket.beginSSL(host, WS_PORT, WS_PATH);
        } else {
            webSocket.begin(host, WS_PORT, WS_PATH);
        }
#endif

        webSocket.onEvent(webSocketEvent);
        webSocket.setReconnectInterval(wsReconnectInterval);
        wsStarted = true;
    }
}

// ==========================================
// ARDUINO SETUP
// ==========================================
void setup() {
    Serial.begin(115200);
    delay(500);

    loadEEPROMConfig();

    // Force Relays OFF during boot according to independent polarity settings
    pinMode(RELAY_OPEN_PIN, OUTPUT);
    pinMode(RELAY_CLOSE_PIN, OUTPUT);
    digitalWrite(RELAY_OPEN_PIN, RELAY_OPEN_STATE_OFF);
    digitalWrite(RELAY_CLOSE_PIN, RELAY_CLOSE_STATE_OFF);
    openRelayActive = false;
    closeRelayActive = false;

    isCalibrated = true; // Auto-calibrated for bench testing without physical limit switches

    // ESP32-S Pin Modes (All safe non-strapping pins with internal pullup support)
    pinMode(ENCODER_A_PIN, INPUT_PULLUP);
    pinMode(ENCODER_B_PIN, INPUT_PULLUP);
    pinMode(PIN_OPEN_LIMIT, INPUT_PULLUP);
    pinMode(PIN_CLOSE_LIMIT, INPUT_PULLUP);
    pinMode(PIN_OVERLOAD_FAULT, INPUT_PULLUP);
    pinMode(PIN_ESTOP, INPUT_PULLUP);

    attachInterrupt(digitalPinToInterrupt(ENCODER_A_PIN), handleEncoderISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENCODER_B_PIN), handleEncoderISR, CHANGE);

    WiFi.setAutoReconnect(true); // Enable Hardware Background Auto-Reconnect Engine

#if defined(ESP8266)
    WiFi.hostname(DEVICE_ID);
#elif defined(ESP32)
    WiFi.setHostname(DEVICE_ID);
#endif

    connectWiFi();
}

// ==========================================
// ARDUINO MAIN LOOP
// ==========================================
void loop() {
    if (captivePortalActive) {
        dnsServer.processNextRequest();
        server.handleClient();
        yield();
        return;
    }

    connectWiFi();

    if (WiFi.status() == WL_CONNECTED) {
        webSocket.loop();
    }

    // Process pending direction change after mandatory 3-second safety pause
    if (pendingMotorState != MOTOR_STOPPED && currentMotorState == MOTOR_STOPPED) {
        if (millis() - stateChangeTime >= MOTOR_DEAD_TIME_MS) {
            MotorState next = pendingMotorState;
            pendingMotorState = MOTOR_STOPPED;
            Serial.printf("[SAFETY PAUSE PASSED] 3-second delay complete. Energizing %s!\n",
                          next == MOTOR_OPENING ? "Relay 1 (P25 - OPEN)" : "Relay 2 (P26 - CLOSE)");
            executeStateTransition(next);
        }
    }

    currentPositionPercent = calculatePositionPercent(encoderCount);
    checkSafetyAndLimits();

    if (millis() - lastHeartbeatTime > HEARTBEAT_INTERVAL_MS) {
        lastHeartbeatTime = millis();
        sendStatusUpdate();
    }

    yield();
}
