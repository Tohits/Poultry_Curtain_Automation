/*
 * ======================================================================================
 * Smart Poultry Farm Curtain Automation - NodeMCU ESP8266 Firmware
 * Microcontroller: NodeMCU ESP8266 (ESP-12E / ESP-12F)
 * Hardware Driver: TWO SEPARATE SINGLE-CHANNEL RELAY MODULES
 *                  - Relay 1 (OPEN):  NodeMCU D1 / GPIO5
 *                  - Relay 2 (CLOSE): NodeMCU D2 / GPIO4
 * Electrical Output: Low-Voltage Signals to Interlocked 230V AC Motor Reversing Contactor
 * ======================================================================================
 */

#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include "config.h"

// ==========================================
// SYSTEM ENUMS & STATE STRUCTURES
// ==========================================
enum MotorState {
    MOTOR_STOPPED = 0,
    MOTOR_OPENING = 1,
    MOTOR_CLOSING = 2,
    MOTOR_FAULT   = 3,
    MOTOR_HOMING  = 4
};

// Global State Variables
WebSocketsClient webSocket;
MotorState currentMotorState = MOTOR_STOPPED;
MotorState pendingMotorState = MOTOR_STOPPED; // State requested after direction dead-time pause

volatile int32_t encoderCount = 0;
int32_t lastEncoderCount = 0;
int32_t targetEncoderCount = 0;
int currentPositionPercent = 0;
int targetPositionPercent = 0;

// Position Validation State (False on reset / power cycle)
bool isCalibrated = false;
bool isFaulted = false;
String faultReason = "";
bool isAuthenticated = false;

// Timers and Non-Blocking Management
unsigned long lastEncoderPulseTime = 0;
unsigned long motorStartTime = 0;
unsigned long stateChangeTime = 0;
unsigned long lastHeartbeatTime = 0;
unsigned long lastWiFiCheckTime = 0;
unsigned long wsReconnectInterval = WS_MIN_RECONNECT_INTERVAL_MS;

// Relay Output Status Tracker
bool openRelayActive = false;
bool closeRelayActive = false;

// ==========================================
// HARDWARE INTERRUPT SERVICE ROUTINES (ISR)
// ==========================================
// Quadrature Encoder Decoding ISR
void ICACHE_RAM_ATTR handleEncoderISR() {
    static uint8_t lastState = 0;
    uint8_t pinA = digitalRead(PIN_ENCODER_A);
    uint8_t pinB = digitalRead(PIN_ENCODER_B);
    uint8_t currentState = (pinA << 1) | pinB;

    if (currentState != lastState) {
        // Quadrature state transition table
        // 00 -> 01 -> 11 -> 10 (Forward - Opening)
        // 00 -> 10 -> 11 -> 01 (Reverse - Closing)
        if ((lastState == 0b00 && currentState == 0b01) ||
            (lastState == 0b01 && currentState == 0b11) ||
            (lastState == 0b11 && currentState == 0b10) ||
            (lastState == 0b10 && currentState == 0b00)) {
            encoderCount++;
        } else if ((lastState == 0b00 && currentState == 0b10) ||
                   (lastState == 0b10 && currentState == 0b11) ||
                   (lastState == 0b11 && currentState == 0b01) ||
                   (lastState == 0b01 && currentState == 0b00)) {
            encoderCount--;
        }
        lastState = currentState;
        lastEncoderPulseTime = millis();
    }
}

// ==========================================
// RELAY CONTROL & SOFTWARE INTERLOCKS
// ==========================================
// Set physical states for the TWO SINGLE-CHANNEL RELAY MODULES
void setRelayOutputs(bool openOn, bool closeOn) {
    // CRITICAL REQUIREMENT 3: Never activate both relays simultaneously!
    if (openOn && closeOn) {
        // Immediate hardware override to prevent contactor short circuit
        digitalWrite(PIN_OPEN_RELAY, RELAY_STATE_OFF);
        digitalWrite(PIN_CLOSE_RELAY, RELAY_STATE_OFF);
        openRelayActive = false;
        closeRelayActive = false;
        triggerFault("HARDWARE_INTERLOCK_DUAL_RELAY_PREVENTED");
        return;
    }

    openRelayActive = openOn;
    closeRelayActive = closeOn;

    // Apply configurable Active-LOW / Active-HIGH relay logic
    digitalWrite(PIN_OPEN_RELAY, openOn ? RELAY_STATE_ON : RELAY_STATE_OFF);
    digitalWrite(PIN_CLOSE_RELAY, closeOn ? RELAY_STATE_ON : RELAY_STATE_OFF);

    Serial.printf("[RELAYS] Relay 1 OPEN (GPIO5): %s | Relay 2 CLOSE (GPIO4): %s\n",
                  openOn ? "ON" : "OFF", closeOn ? "ON" : "OFF");
}

// Immediately de-energize both single-channel relay modules (OFF/OFF)
void safeStopMotor() {
    setRelayOutputs(false, false);
    if (currentMotorState != MOTOR_FAULT) {
        currentMotorState = MOTOR_STOPPED;
    }
    pendingMotorState = MOTOR_STOPPED;
}

// ==========================================
// FAULT HANDLING & EMERGENCY SHUTDOWN
// ==========================================
// REQUIREMENT 7: On emergency stop, encoder failure, motor timeout or fault, deactivate both outputs
void triggerFault(String reason) {
    safeStopMotor(); // Deactivates BOTH single-channel relays immediately
    currentMotorState = MOTOR_FAULT;
    isFaulted = true;
    faultReason = reason;
    Serial.printf("[FAULT TRIGGERED] System Halted. Reason: %s\n", reason.c_str());
    sendStatusUpdate();
}

void clearFault() {
    isFaulted = false;
    faultReason = "";
    currentMotorState = MOTOR_STOPPED;
    Serial.println("[FAULT CLEARED] Fault state reset. Relays remain OFF.");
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
// MOTOR DIRECTION CONTROL MACHINE
// ==========================================
void requestMotorMovement(MotorState desiredState) {
    if (isFaulted) {
        Serial.println("[MOTOR REJECTED] System is in FAULT state!");
        return;
    }

    // REQUIREMENT 9: Never resume motor operation automatically after reset without position validation
    if (!isCalibrated && desiredState != MOTOR_HOMING) {
        Serial.println("[MOTOR REJECTED] Unvalidated position after reset. Homing required prior to position commands.");
        return;
    }

    if (desiredState == currentMotorState) return;

    // Direct Stop Request
    if (desiredState == MOTOR_STOPPED) {
        safeStopMotor();
        sendStatusUpdate();
        return;
    }

    // REQUIREMENT 4: Before changing direction, deactivate both relays and wait at least 500 ms
    if ((currentMotorState == MOTOR_OPENING && desiredState == MOTOR_CLOSING) ||
        (currentMotorState == MOTOR_CLOSING && desiredState == MOTOR_OPENING)) {

        Serial.printf("[DEAD-TIME PAUSE] Reversing direction. Deactivating both relays for %d ms...\n", MOTOR_DEAD_TIME_MS);
        safeStopMotor(); // Both relays OFF
        pendingMotorState = desiredState;
        stateChangeTime = millis();
        return;
    }

    // Safe startup from STOPPED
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
        Serial.println("[MOTOR EXECUTE] Opening: Relay 1 (OPEN) = ON, Relay 2 (CLOSE) = OFF");
        setRelayOutputs(true, false);
    } else if (nextState == MOTOR_CLOSING || nextState == MOTOR_HOMING) {
        Serial.println(nextState == MOTOR_HOMING ?
                       "[MOTOR EXECUTE] Homing: Relay 1 (OPEN) = OFF, Relay 2 (CLOSE) = ON" :
                       "[MOTOR EXECUTE] Closing: Relay 1 (OPEN) = OFF, Relay 2 (CLOSE) = ON");
        setRelayOutputs(false, true);
    }
    sendStatusUpdate();
}

// ==========================================
// WEBSOCKET COMMUNICATION & MESSAGING
// ==========================================
void sendStatusUpdate() {
    if (!webSocket.isConnected() || !isAuthenticated) return;

    StaticJsonDocument<256> doc;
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

    if (error) {
        Serial.printf("[JSON ERROR] Failed to parse WebSocket payload: %s\n", error.c_str());
        return;
    }

    const char* type = doc["type"] | "";
    const char* commandId = doc["commandId"] | "";

    Serial.printf("[WS RECV] Type: %s\n", type);

    if (strcmp(type, "AUTH_RESPONSE") == 0) {
        bool authSuccess = doc["success"] | false;
        if (authSuccess) {
            isAuthenticated = true;
            wsReconnectInterval = WS_MIN_RECONNECT_INTERVAL_MS;
            Serial.println("[AUTH SUCCESS] Device authenticated with cloud gateway.");
            sendStatusUpdate();
        } else {
            isAuthenticated = false;
            String msg = doc["message"] | "Auth failed";
            Serial.printf("[AUTH REJECTED] %s\n", msg.c_str());
        }
    }
    else if (strcmp(type, "SET_POSITION") == 0) {
        // REQUIREMENT 9 check: Position validation after reset
        if (!isCalibrated) {
            sendCommandResult(commandId, false, "Position unvalidated after reset. Run Homing procedure first.");
            return;
        }

        if (!doc.containsKey("target")) {
            sendCommandResult(commandId, false, "Missing 'target' position value");
            return;
        }

        int target = doc["target"];
        if (target < 0 || target > 100) {
            sendCommandResult(commandId, false, "Target position must be between 0 and 100%");
            return;
        }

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
        sendCommandResult(commandId, true, "Emergency stop requested. Motor halted.");
    }
    else if (strcmp(type, "START_HOMING") == 0) {
        isCalibrated = false;
        requestMotorMovement(MOTOR_HOMING);
        sendCommandResult(commandId, true, "Homing procedure initiated.");
    }
    else if (strcmp(type, "CLEAR_FAULT") == 0) {
        clearFault();
        sendCommandResult(commandId, true, "Fault state cleared.");
    }
}

void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
    switch (type) {
        case WStype_DISCONNECTED:
            Serial.println("[WS DISCONNECTED] Connection to cloud gateway lost!");
            isAuthenticated = false;
            // REQUIREMENT 8: On Wi-Fi / WebSocket disconnection, do not accept new commands;
            // an existing operation may finish only under local hardware safety supervision.
            Serial.println("[WS NOTICE] Disconnected. In-flight movement supervised by local limits and encoder checks.");
            break;

        case WStype_CONNECTED:
            Serial.printf("[WS CONNECTED] Connected to %s\n", WS_HOST);
            // Send AUTH Token immediately
            {
                StaticJsonDocument<256> authDoc;
                authDoc["type"] = "AUTH";
                authDoc["token"] = DEVICE_JWT_TOKEN;
                authDoc["deviceId"] = DEVICE_ID;
                String authPayload;
                serializeJson(authDoc, authPayload);
                webSocket.sendTXT(authPayload);
                Serial.println("[AUTH SENT] Transmitted device token.");
            }
            break;

        case WStype_TEXT:
            handleWebSocketMessage(payload, length);
            break;

        case WStype_BIN:
        case WStype_ERROR:
        case WStype_FRAGMENT_TEXT_START:
        case WStype_FRAGMENT_BIN_START:
        case WStype_FRAGMENT:
        case WStype_FRAGMENT_FIN:
            break;
    }
}

// ==========================================
// MONITORING & LOCAL HARDWARE SAFETY ENGINE
// ==========================================
void checkSafetyAndLimits() {
    // 1. REQUIREMENT 7: Hardwired Emergency Stop Push Button
    if (digitalRead(PIN_ESTOP) == ESTOP_TRIGGERED) {
        if (currentMotorState != MOTOR_FAULT) {
            triggerFault("EMERGENCY_STOP_BUTTON_PRESSED");
        }
        return;
    }

    // 2. REQUIREMENT 7: Motor Thermal Overload Relay Input
    if (digitalRead(PIN_OVERLOAD_FAULT) == OVERLOAD_TRIGGERED) {
        if (currentMotorState != MOTOR_FAULT) {
            triggerFault("MOTOR_THERMAL_OVERLOAD_TRIPPED");
        }
        return;
    }

    // 3. REQUIREMENT 6: Physical Limit Switch Verification
    bool openLimitHit = (digitalRead(PIN_OPEN_LIMIT) == LIMIT_SWITCH_TRIGGERED);
    bool closeLimitHit = (digitalRead(PIN_CLOSE_LIMIT) == LIMIT_SWITCH_TRIGGERED);

    // Limit Switch Handling during OPENING direction
    if (currentMotorState == MOTOR_OPENING) {
        if (openLimitHit) {
            safeStopMotor(); // Both relays OFF
            encoderCount = ENCODER_MAX_COUNT;
            currentPositionPercent = 100;
            isCalibrated = true;
            Serial.println("[LIMIT HIT] Fully Open limit switch reached. Both relays OFF. Position = 100%.");
            sendStatusUpdate();
            return;
        }
    }

    // Limit Switch Handling during CLOSING or HOMING direction
    if (currentMotorState == MOTOR_CLOSING || currentMotorState == MOTOR_HOMING) {
        if (closeLimitHit) {
            safeStopMotor(); // Both relays OFF
            encoderCount = ENCODER_MIN_COUNT;
            currentPositionPercent = 0;
            isCalibrated = true;
            Serial.println("[LIMIT HIT] Fully Closed limit switch reached. Both relays OFF. Position calibrated = 0%.");
            sendStatusUpdate();
            return;
        }
    }

    // 4. REQUIREMENT 5: Encoder Target Position Cutoff
    if (currentMotorState == MOTOR_OPENING) {
        if (encoderCount >= targetEncoderCount - POSITION_TOLERANCE) {
            safeStopMotor(); // Both relays OFF
            Serial.printf("[TARGET REACHED] Reached target %d%% (Encoder Count: %d). Both relays OFF.\n",
                          targetPositionPercent, (int)encoderCount);
            sendStatusUpdate();
        }
    } else if (currentMotorState == MOTOR_CLOSING) {
        if (encoderCount <= targetEncoderCount + POSITION_TOLERANCE) {
            safeStopMotor(); // Both relays OFF
            Serial.printf("[TARGET REACHED] Reached target %d%% (Encoder Count: %d). Both relays OFF.\n",
                          targetPositionPercent, (int)encoderCount);
            sendStatusUpdate();
        }
    }

    // 5. REQUIREMENT 7: Motor Run Time Limit Protection
    if (currentMotorState == MOTOR_OPENING || currentMotorState == MOTOR_CLOSING || currentMotorState == MOTOR_HOMING) {
        if (millis() - motorStartTime > MAX_MOTOR_RUN_TIME_MS) {
            triggerFault("MOTOR_RUN_TIMEOUT_EXCEEDED");
            return;
        }

        // 6. REQUIREMENT 7: Encoder Stall / Pulse Loss Detection
        if (millis() - lastEncoderPulseTime > ENCODER_STALL_TIMEOUT_MS) {
            triggerFault("ENCODER_STALL_NO_PULSES_DETECTED");
            return;
        }

        // 7. REQUIREMENT 7: Encoder Direction Reverse Mismatch
        int32_t countDelta = encoderCount - lastEncoderCount;
        if (millis() - motorStartTime > 1000) { // Verify after 1s motor spin-up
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
// WI-FI CONNECTION ENGINE
// ==========================================
void connectWiFi() {
    if (WiFi.status() == WL_CONNECTED) return;

    if (millis() - lastWiFiCheckTime > WIFI_RECONNECT_MS) {
        lastWiFiCheckTime = millis();
        Serial.printf("[Wi-Fi] Connecting to SSID: %s...\n", WIFI_SSID);
        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}

// ==========================================
// ARDUINO SETUP
// ==========================================
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n\n==========================================");
    Serial.println("POULTRY CURTAIN AUTOMATION FIRMWARE BOOTING");
    Serial.println("Relay Hardware: TWO SINGLE-CHANNEL RELAY MODULES");
    Serial.println("==========================================");

    // REQUIREMENT 1: Initialize both relay GPIO outputs
    pinMode(PIN_OPEN_RELAY, OUTPUT);
    pinMode(PIN_CLOSE_RELAY, OUTPUT);

    // REQUIREMENT 1: Force BOTH relay outputs to OFF BEFORE connecting to Wi-Fi
    digitalWrite(PIN_OPEN_RELAY, RELAY_STATE_OFF);
    digitalWrite(PIN_CLOSE_RELAY, RELAY_STATE_OFF);
    openRelayActive = false;
    closeRelayActive = false;
    Serial.println("[BOOT SAFETY] Relay 1 OPEN and Relay 2 CLOSE set to OFF prior to Wi-Fi initialization.");

    // REQUIREMENT 9: Position unvalidated on reset
    isCalibrated = false;

    // Sensor & Input Pin Configuration
    pinMode(PIN_ENCODER_A, INPUT_PULLUP);
    pinMode(PIN_ENCODER_B, INPUT_PULLUP);
    pinMode(PIN_OPEN_LIMIT, INPUT_PULLUP);
    pinMode(PIN_CLOSE_LIMIT, INPUT_PULLUP);
    pinMode(PIN_OVERLOAD_FAULT, INPUT_PULLUP);
    pinMode(PIN_ESTOP, INPUT_PULLUP);

    // Attach Encoder Hardware Interrupts
    attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_A), handleEncoderISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_B), handleEncoderISR, CHANGE);

    // Wi-Fi Connection
    WiFi.hostname(DEVICE_ID);
    connectWiFi();

    // WebSocket Configuration with BearSSL TLS
    if (WS_USE_SSL) {
        webSocket.beginSSL(WS_HOST, WS_PORT, WS_PATH, RENDER_SSL_FINGERPRINT);
    } else {
        webSocket.begin(WS_HOST, WS_PORT, WS_PATH);
    }

    webSocket.onEvent(webSocketEvent);
    webSocket.setReconnectInterval(wsReconnectInterval);

    Serial.println("[BOOT COMPLETE] Hardware initialized. System ready in UNCALIBRATED state.");
}

// ==========================================
// MAIN ARDUINO LOOP
// ==========================================
void loop() {
    // 1. Service Network Connections
    connectWiFi();
    if (WiFi.status() == WL_CONNECTED) {
        webSocket.loop();
    }

    // 2. REQUIREMENT 4: Process Direction Change after >= 500 ms Dead-time Delay
    if (pendingMotorState != MOTOR_STOPPED && currentMotorState == MOTOR_STOPPED) {
        if (millis() - stateChangeTime >= MOTOR_DEAD_TIME_MS) {
            MotorState next = pendingMotorState;
            pendingMotorState = MOTOR_STOPPED;
            executeStateTransition(next);
        }
    }

    // 3. Update Position Calculation
    currentPositionPercent = calculatePositionPercent(encoderCount);

    // 4. REQUIREMENT 6, 7 & 8: Local Hardware Safety Supervision Loop
    checkSafetyAndLimits();

    // 5. Periodic Heartbeat & Status Telemetry
    if (millis() - lastHeartbeatTime > HEARTBEAT_INTERVAL_MS) {
        lastHeartbeatTime = millis();
        sendStatusUpdate();
    }

    yield(); // Prevent ESP8266 Watchdog Reset (WDT)
}
