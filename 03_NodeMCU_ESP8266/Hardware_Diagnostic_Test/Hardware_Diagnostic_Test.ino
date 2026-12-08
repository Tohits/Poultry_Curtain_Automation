/*
 * ======================================================================================
 * STANDALONE HARDWARE DIAGNOSTIC TEST SKETCH
 * Microcontroller: NodeMCU ESP8266 (ESP-12E Module)
 * File: 03_NodeMCU_ESP8266/Hardware_Diagnostic_Test/Hardware_Diagnostic_Test.ino
 *
 * PURPOSE: Standalone low-voltage bench test for single-channel relays, quadrature encoder,
 *          and input limit switches.
 *
 * IMPORTANT: KEEP 230V AC MOTOR AND CONTACTOR COILS DISCONNECTED DURING THIS TEST!
 * ======================================================================================
 */

#include <Arduino.h>

// Pin Definitions
#define RELAY_OPEN_PIN      5   // NodeMCU D1 / GPIO5
#define RELAY_CLOSE_PIN     4   // NodeMCU D2 / GPIO4
#define ENCODER_A_PIN       14  // NodeMCU D5 / GPIO14
#define ENCODER_B_PIN       12  // NodeMCU D6 / GPIO12
#define PIN_OPEN_LIMIT      13  // NodeMCU D7 / GPIO13
#define PIN_CLOSE_LIMIT     16  // NodeMCU D0 / GPIO16 (Requires external 10k pullup to 3.3V)
#define PIN_OVERLOAD_FAULT  2   // NodeMCU D4 / GPIO2
#define PIN_ESTOP           0   // NodeMCU D3 / GPIO0

#define RELAY_ACTIVE_LOW    true
#define RELAY_STATE_ON   (RELAY_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_STATE_OFF  (RELAY_ACTIVE_LOW ? HIGH : LOW)

volatile int32_t encoderCount = 0;
bool r1State = false;
bool r2State = false;

void ICACHE_RAM_ATTR handleEncoderISR() {
    static uint8_t lastState = 0;
    static uint32_t lastTime = 0;
    if (micros() - lastTime < 50) return;
    lastTime = micros();

    uint8_t pinA = digitalRead(ENCODER_A_PIN);
    uint8_t pinB = digitalRead(ENCODER_B_PIN);
    uint8_t currentState = (pinA << 1) | pinB;

    if (currentState != lastState) {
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
    }
}

void printMenu() {
    Serial.println("\n==========================================");
    Serial.println("   POULTRY CURTAIN HARDWARE DIAGNOSTIC   ");
    Serial.println("==========================================");
    Serial.println("Press '1': Toggle Relay 1 (OPEN - D1/GPIO5)");
    Serial.println("Press '2': Toggle Relay 2 (CLOSE - D2/GPIO4)");
    Serial.println("Press 'e': Read Live Encoder Pulse Count (D5/D6)");
    Serial.println("Press 's': Read Sensors & Limit Switches");
    Serial.println("Press 'm': Test 70% Target Math Calculation");
    Serial.println("Press '0': Turn BOTH Relays OFF");
    Serial.println("==========================================");
}

void setup() {
    Serial.begin(115200);
    delay(500);

    // Boot Safety: Force both relays OFF immediately
    pinMode(RELAY_OPEN_PIN, OUTPUT);
    pinMode(RELAY_CLOSE_PIN, OUTPUT);
    digitalWrite(RELAY_OPEN_PIN, RELAY_STATE_OFF);
    digitalWrite(RELAY_CLOSE_PIN, RELAY_STATE_OFF);

    pinMode(ENCODER_A_PIN, INPUT_PULLUP);
    pinMode(ENCODER_B_PIN, INPUT_PULLUP);
    pinMode(PIN_OPEN_LIMIT, INPUT_PULLUP);
    pinMode(PIN_CLOSE_LIMIT, INPUT); // External 10k resistor to 3.3V
    pinMode(PIN_OVERLOAD_FAULT, INPUT_PULLUP);
    pinMode(PIN_ESTOP, INPUT_PULLUP);

    attachInterrupt(digitalPinToInterrupt(ENCODER_A_PIN), handleEncoderISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENCODER_B_PIN), handleEncoderISR, CHANGE);

    Serial.println("[DIAGNOSTIC BOOT] Both relays forced OFF.");
    printMenu();
}

void loop() {
    if (Serial.available() > 0) {
        char cmd = Serial.read();

        if (cmd == '1') {
            r1State = !r1State;
            r2State = false; // Prevent dual activation
            digitalWrite(RELAY_CLOSE_PIN, RELAY_STATE_OFF);
            digitalWrite(RELAY_OPEN_PIN, r1State ? RELAY_STATE_ON : RELAY_STATE_OFF);
            Serial.printf("[TEST] Relay 1 OPEN (D1/GPIO5): %s | Relay 2 CLOSE: OFF\n", r1State ? "ON" : "OFF");
        }
        else if (cmd == '2') {
            r2State = !r2State;
            r1State = false; // Prevent dual activation
            digitalWrite(RELAY_OPEN_PIN, RELAY_STATE_OFF);
            digitalWrite(RELAY_CLOSE_PIN, r2State ? RELAY_STATE_ON : RELAY_STATE_OFF);
            Serial.printf("[TEST] Relay 1 OPEN: OFF | Relay 2 CLOSE (D2/GPIO4): %s\n", r2State ? "ON" : "OFF");
        }
        else if (cmd == '0') {
            r1State = false;
            r2State = false;
            digitalWrite(RELAY_OPEN_PIN, RELAY_STATE_OFF);
            digitalWrite(RELAY_CLOSE_PIN, RELAY_STATE_OFF);
            Serial.println("[TEST] BOTH Relays Forced OFF.");
        }
        else if (cmd == 'e') {
            Serial.printf("[ENCODER LIVE COUNT] Current Count: %d pulses\n", (int)encoderCount);
        }
        else if (cmd == 's') {
            Serial.println("--- LIVE SENSOR INPUT READINGS ---");
            Serial.printf("  Open Limit (D7/GPIO13): %s\n", digitalRead(PIN_OPEN_LIMIT) == LOW ? "TRIGGERED (LOW)" : "OPEN (HIGH)");
            Serial.printf("  Closed Limit (D0/GPIO16): %s (External 10k Pullup)\n", digitalRead(PIN_CLOSE_LIMIT) == LOW ? "TRIGGERED (LOW)" : "OPEN (HIGH)");
            Serial.printf("  Emergency Stop (D3/GPIO0): %s\n", digitalRead(PIN_ESTOP) == LOW ? "PRESSED (LOW)" : "NORMAL (HIGH)");
            Serial.printf("  Thermal Overload (D4/GPIO2): %s\n", digitalRead(PIN_OVERLOAD_FAULT) == LOW ? "TRIPPED (LOW)" : "NORMAL (HIGH)");
        }
        else if (cmd == 'm') {
            int targetPct = 70;
            int32_t minCount = 0;
            int32_t maxCount = 2000;
            int32_t targetCount = minCount + (int32_t)(((float)targetPct / 100.0) * (float)(maxCount - minCount));
            Serial.printf("[MATH TEST] Target %d%% of 2000 counts = %d pulses.\n", targetPct, (int)targetCount);
        }
        else if (cmd == 'h') {
            printMenu();
        }
    }
}
