/*
 * ======================================================================================
 * HiveMQ Cloud MQTT Curtain Controller for ESP32
 * Microcontroller: ESP32-S / ESP32 Dev Board
 * Relay 1 (OPEN) : Pin P33 (GPIO33 - Active-HIGH: HIGH = ON, LOW = OFF)
 * Relay 2 (CLOSE): Pin P25 (GPIO25 - Active-LOW:  LOW = ON, HIGH = OFF)
 * Encoder Pins   : Pin P18 (CLK) & Pin P19 (DT)
 * Features: Live ESP Online/Offline LWT Status, HiveMQ Cloud TLS (Port 8883),
 *           WiFiManager Captive Portal, Closed-Loop Delta Pulse Target Math (200 Pulses)
 * ======================================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiManager.h>  // https://github.com/tzapu/WiFiManager
#include <PubSubClient.h> // https://github.com/knolleary/pubsubclient
#include "esp_task_wdt.h"

// Watchdog Timeout (10 seconds)
#define WDT_TIMEOUT 10
#define MAX_PULSES 200 // 100% total travel = 200 pulses (1% = 2 pulses)

// HiveMQ Cloud Credentials
const char* MQTT_BROKER = "93bad3def29641e399de9a7b9c676613.s1.eu.hivemq.cloud";
const int MQTT_BROKER_PORT = 8883; // TLS Secure Port
const char* MQTT_USER = "tohits";
const char* MQTT_PASS = "toh123@TOH";

const char* TOPIC_CONTROL    = "curtain/control";
const char* TOPIC_STATUS     = "curtain/status";
const char* TOPIC_ESP_STATUS = "curtain/esp_status";

// Pin Assignments
const int RELAY_FWD = 33; // Relay 1 (OPEN)  - Active-HIGH: LOW = OFF, HIGH = ON
const int RELAY_REV = 25; // Relay 2 (CLOSE) - Active-LOW:  HIGH = OFF, LOW = ON

const int ENCODER_PIN_CLK = 18; // Interrupt Channel A
const int ENCODER_PIN_DT  = 19; // Interrupt Channel B

// TLS Secure Client & PubSubClient
WiFiClientSecure espClient;
PubSubClient client(espClient);

// Closed-Loop Position Variables
volatile long pulseCount = 0;   // Measured delta pulses for current movement
long targetPulse = 0;            // Target delta pulses to travel
int selectedPercent = 0;        // Requested percentage from MQTT
int lastKnownPercent = 0;       // Saved settled curtain position percentage

bool motorRunning = false;
int currentDirection = 0; // 0: Stopped, 1: Fwd (OPEN), 2: Rev (CLOSE)

// ==========================================
// ROTARY ENCODER ISR
// ==========================================
void IRAM_ATTR countPulses() {
  static uint8_t lastState = 0;
  static uint32_t lastInterruptTime = 0;

  uint32_t now = micros();
  if (now - lastInterruptTime < 50) return; // 50us debounce
  lastInterruptTime = now;

  uint8_t pinA = digitalRead(ENCODER_PIN_CLK);
  uint8_t pinB = digitalRead(ENCODER_PIN_DT);
  uint8_t currentState = (pinA << 1) | pinB;

  if (currentState != lastState) {
    pulseCount++; // Increment pulse count magnitude
    lastState = currentState;
  }
}

// Publish Live Telemetry to MQTT
void publishStatus() {
  if (client.connected()) {
    String stateStr = "stopped";
    if (currentDirection == 1) stateStr = "opening";
    else if (currentDirection == 2) stateStr = "closing";

    String payload = "{\"position\":" + String(lastKnownPercent) +
                     ",\"motorState\":\"" + stateStr + "\"" +
                     ",\"pulses\":" + String(pulseCount) + "}";
    client.publish(TOPIC_STATUS, payload.c_str());
  }
}

// ==========================================
// RELAY CONTROL & SAFETY INTERLOCKS
// ==========================================
void safeStop() {
  // STRICTLY DE-ENERGIZE BOTH RELAYS
  digitalWrite(RELAY_FWD, LOW);  // P33 Active-HIGH -> LOW = OFF
  digitalWrite(RELAY_REV, HIGH); // P25 Active-LOW  -> HIGH = OFF
  motorRunning = false;
  currentDirection = 0;
  targetPulse = 0;
  publishStatus();
}

void startMotor(int direction) {
  safeStop();
  delay(100); // 100ms direction change interlock dead-time

  pulseCount = 0; // Reset delta pulse counter for new move
  motorRunning = true;
  currentDirection = direction;

  if (direction == 1) {
    // Forward Movement -> Relay 1 (P33 - OPEN) ON
    digitalWrite(RELAY_FWD, HIGH);
    Serial.printf("[MOTOR START] Direction: UP (OPEN) -> Relay 1 (P33) ON | Target Delta: %ld Pulses\n", targetPulse);
  } else if (direction == 2) {
    // Reverse Movement -> Relay 2 (P25 - CLOSE) ON
    digitalWrite(RELAY_REV, LOW);
    Serial.printf("[MOTOR START] Direction: DOWN (CLOSE) -> Relay 2 (P25) ON | Target Delta: %ld Pulses\n", targetPulse);
  }
  publishStatus();
}

// ==========================================
// MQTT CALLBACK HANDLER (SLIDER DELTA MATH)
// ==========================================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  message.trim();

  selectedPercent = message.toInt();
  selectedPercent = constrain(selectedPercent, 0, 100);

  long newTarget = (MAX_PULSES * selectedPercent) / 100;
  long prevTarget = (MAX_PULSES * lastKnownPercent) / 100;

  Serial.printf("\n[MQTT RECEIVED] Topic: %s | Message: %d%% | NewTarget: %ld | PrevTarget: %ld\n",
                topic, selectedPercent, newTarget, prevTarget);

  if (newTarget != prevTarget) {
    int dir = (newTarget > prevTarget) ? 1 : 2; // 1 = UP (OPEN), 2 = DOWN (CLOSE)
    targetPulse = abs(newTarget - prevTarget);  // Calculated delta pulses
    startMotor(dir);
  } else {
    safeStop();
    Serial.println("  Already at requested position!");
  }
}

// ==========================================
// MQTT RECONNECT ENGINE WITH LAST WILL (LWT)
// ==========================================
void reconnectMQTT() {
  if (!client.connected()) {
    Serial.print("[MQTT] Connecting to HiveMQ Cloud Broker...");
    String clientId = "ESP32_Curtain_" + String(random(0xffff), HEX);

    // Register Last Will & Testament (LWT): If ESP drops Wi-Fi/power, broker publishes "offline"
    if (client.connect(clientId.c_str(), MQTT_USER, MQTT_PASS, TOPIC_ESP_STATUS, 1, true, "offline")) {
      Serial.println(" CONNECTED!");

      // Publish "online" status (retained) to curtain/esp_status
      client.publish(TOPIC_ESP_STATUS, "online", true);

      client.subscribe(TOPIC_CONTROL);
      Serial.printf("[MQTT] Subscribed to topic: %s\n", TOPIC_CONTROL);
      publishStatus();
    } else {
      Serial.printf(" FAILED! Rc=%d. Retrying...\n", client.state());
    }
  }
}

// ==========================================
// ARDUINO SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(100);

  // Configure Relays & Force BOTH OFF at bootup
  digitalWrite(RELAY_FWD, LOW);  // P33 Active-HIGH -> LOW = OFF
  digitalWrite(RELAY_REV, HIGH); // P25 Active-LOW  -> HIGH = OFF
  pinMode(RELAY_FWD, OUTPUT);
  pinMode(RELAY_REV, OUTPUT);
  safeStop();

  // Configure Encoder Pins
  pinMode(ENCODER_PIN_CLK, INPUT_PULLUP);
  pinMode(ENCODER_PIN_DT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_CLK), countPulses, RISING);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_DT), countPulses, RISING);

  // Initialize Watchdog Timer
#if ESP_IDF_VERSION_MAJOR >= 5
  esp_task_wdt_config_t wdt_config = {
    .timeout_ms = WDT_TIMEOUT * 1000,
    .idle_core_mask = 0,
    .trigger_panic = true
  };
  esp_task_wdt_init(&wdt_config);
  esp_task_wdt_add(NULL);
#else
  esp_task_wdt_init(WDT_TIMEOUT, true);
  esp_task_wdt_add(NULL);
#endif

  // WiFiManager AutoConnect
  WiFi.mode(WIFI_STA);
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);
  if (!wm.autoConnect("ESP32_Curtain_Setup")) {
    Serial.println("[Wi-Fi] Config Portal Timeout. Restarting...");
    ESP.restart();
  }

  Serial.println("\n[Wi-Fi CONNECTED]");
  Serial.print("  IP Address: ");
  Serial.println(WiFi.localIP());

  // Configure TLS Security for HiveMQ Cloud
  espClient.setInsecure(); // Skip X.509 cert validation for HiveMQ Cloud TLS

  // Configure PubSubClient MQTT Server & Callback
  client.setServer(MQTT_BROKER, MQTT_BROKER_PORT);
  client.setCallback(mqttCallback);

  reconnectMQTT();
}

// ==========================================
// ARDUINO MAIN LOOP
// ==========================================
void loop() {
  esp_task_wdt_reset(); // Reset Watchdog Timer

  // Closed-loop Encoder Target Checking Engine
  if (motorRunning && targetPulse > 0) {
    if (pulseCount >= targetPulse) {
      lastKnownPercent = selectedPercent; // Save settled curtain position
      safeStop();
      Serial.printf("[TARGET REACHED] Delta Pulses: %ld / %ld | Settled at %d%% | BOTH RELAYS OFF ⚪\n",
                    pulseCount, targetPulse, lastKnownPercent);
    }
  }

  // Maintain MQTT Connection
  if (!client.connected()) {
    static unsigned long lastReconnectAttempt = 0;
    if (millis() - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = millis();
      reconnectMQTT();
    }
  } else {
    client.loop();
  }

  yield();
}
