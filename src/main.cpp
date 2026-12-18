#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

// ─── WiFi credentials & Telegram config ─────────────────────
// WIFI_SSID, WIFI_PASS, BOT_TOKEN and CHAT_ID are defined in secrets.h
#include "secrets.h"

#define MQ2_PIN 34
#define MQ7_PIN 33
#define DHT_PIN 4
#define DHT_TYPE DHT11
#define BUZZER_PIN 19
#define LED_RED 22
#define LED_BLUE 18

#define MQ2_THRESHOLD 1000
#define MQ7_THRESHOLD 1000
#define TEMP_THRESHOLD 40.0
#define WIFI_TIMEOUT_MS 20000
#define TELEGRAM_COOLDOWN_MS 5000
#define BUZZER_ON_MS 200
#define BUZZER_OFF_MS 2000

DHT dht(DHT_PIN, DHT_TYPE);

unsigned long lastTelegramTime = 0;
unsigned long lastBuzzerToggle = 0;
unsigned long lastDHTRead = 0;
unsigned long wifiStartTime = 0;
unsigned long lastAlarmChangeTime = 0;

float currentTemp = 0;
float currentHumid = 0;

bool wifiConnected = false;
bool isAlarmActive = false;
bool buzzerState = false;

// Track which sensors are in alarm
bool gasAlarm = false;
bool coAlarm = false;
bool tempAlarm = false;

void sendTelegram(String message) {
  if (!wifiConnected) return;

  unsigned long now = millis();
  if (now - lastTelegramTime < TELEGRAM_COOLDOWN_MS) return;

  HTTPClient http;
  String url = "https://api.telegram.org/bot" + String(BOT_TOKEN) + "/sendMessage";
  http.begin(url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  String body = "chat_id=" + String(CHAT_ID) + "&text=" + message;
  int code = http.POST(body);
  Serial.println("Telegram response: " + String(code));
  http.end();

  lastTelegramTime = now;
}

void checkAndSendAlerts(int mq2Val, int mq7Val, float temp) {
  String alertMessage = "";
  bool newAlarmDetected = false;

  // Check each sensor
  if (mq2Val > MQ2_THRESHOLD && !gasAlarm) {
    alertMessage = "⚠️ GAS/SMOKE detected! MQ2=" + String(mq2Val) + " (Threshold: 1000)";
    gasAlarm = true;
    newAlarmDetected = true;
  } else if (mq2Val <= MQ2_THRESHOLD && gasAlarm) {
    gasAlarm = false;
    newAlarmDetected = true;
  }

  if (mq7Val > MQ7_THRESHOLD && !coAlarm) {
    alertMessage = "⚠️ CARBON MONOXIDE detected! MQ7=" + String(mq7Val) + " (Threshold: 1000)";
    coAlarm = true;
    newAlarmDetected = true;
  } else if (mq7Val <= MQ7_THRESHOLD && coAlarm) {
    coAlarm = false;
    newAlarmDetected = true;
  }

  if (temp > TEMP_THRESHOLD && !tempAlarm) {
    alertMessage = "⚠️ HIGH TEMPERATURE detected! Temp=" + String(temp) + "°C (Threshold: 40.0°C)";
    tempAlarm = true;
    newAlarmDetected = true;
  } else if (temp <= TEMP_THRESHOLD && tempAlarm) {
    tempAlarm = false;
    newAlarmDetected = true;
  }

  // Send alert if new alarm started
  if (newAlarmDetected && alertMessage != "") {
    sendTelegram(alertMessage);
  }

  // Send summary if multiple alarms active and state changed
  if (newAlarmDetected) {
    String summary = "";
    if (gasAlarm) summary += "Gas/Smoke ";
    if (coAlarm) summary += "CO ";
    if (tempAlarm) summary += "High Temp ";

    if ((gasAlarm && coAlarm) || (gasAlarm && tempAlarm) || (coAlarm && tempAlarm)) {
      sendTelegram("⚠️ MULTIPLE ALARMS: " + summary);
    }
  }
}

void controlBuzzerAndLEDs() {
  // Update alarm active state
  bool previousAlarmState = isAlarmActive;
  isAlarmActive = (gasAlarm || coAlarm || tempAlarm);

  // Control LEDs based on alarm type
  if (gasAlarm || coAlarm) {
    digitalWrite(LED_RED, HIGH);
  } else {
    digitalWrite(LED_RED, LOW);
  }

  if (tempAlarm) {
    digitalWrite(LED_BLUE, HIGH);
  } else {
    digitalWrite(LED_BLUE, LOW);
  }

  // Buzzer control with safe duty cycle
  if (isAlarmActive) {
    unsigned long now = millis();

    // Toggle buzzer based on timing
    if (buzzerState && (now - lastBuzzerToggle >= BUZZER_ON_MS)) {
      digitalWrite(BUZZER_PIN, LOW);
      buzzerState = false;
      lastBuzzerToggle = now;
    } else if (!buzzerState && (now - lastBuzzerToggle >= BUZZER_OFF_MS)) {
      digitalWrite(BUZZER_PIN, HIGH);
      buzzerState = true;
      lastBuzzerToggle = now;
    }
  } else {
    // No alarm - ensure buzzer is OFF
    digitalWrite(BUZZER_PIN, LOW);
    buzzerState = false;
  }

  // Print alarm state changes to Serial
  if (previousAlarmState != isAlarmActive) {
    if (isAlarmActive) {
      Serial.println("!!! ALARM ACTIVATED !!!");
    } else {
      Serial.println("!!! ALL CLEAR - System Normal !!!");
    }
  }
}

void connectWiFiWithTimeout() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  wifiStartTime = millis();

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");

    if (millis() - wifiStartTime >= WIFI_TIMEOUT_MS) {
      Serial.println("\nWiFi connection TIMEOUT! Running in OFFLINE mode.");
      wifiConnected = false;
      return;
    }
  }

  Serial.println("\nWiFi connected: " + WiFi.localIP().toString());
  wifiConnected = true;
  sendTelegram("Kitchen Alarm ONLINE - System armed (Thresholds: Gas/CO=1000, Temp=40°C)");
}

void setup() {
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_BLUE, LOW);

  dht.begin();
  delay(3000); // DHT11 boot delay

  connectWiFiWithTimeout();
}

void loop() {
  // Read DHT11 every 3 seconds minimum
  if (millis() - lastDHTRead >= 3000) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) currentTemp = t;
    if (!isnan(h)) currentHumid = h;
    lastDHTRead = millis();
  }

  // Read gas sensors
  int mq2Val = analogRead(MQ2_PIN);
  int mq7Val = analogRead(MQ7_PIN);

  // Print sensor values to Serial Monitor
  Serial.printf("MQ2: %d | MQ7: %d | Temp: %.1fC | Humidity: %.1f%% | ",
                mq2Val, mq7Val, currentTemp, currentHumid);

  // Print alarm status
  if (gasAlarm) Serial.print("[GAS] ");
  if (coAlarm) Serial.print("[CO] ");
  if (tempAlarm) Serial.print("[TEMP] ");
  Serial.println();

  // Check thresholds and send alerts
  checkAndSendAlerts(mq2Val, mq7Val, currentTemp);

  // Control buzzer and LEDs based on alarms
  controlBuzzerAndLEDs();

  delay(2000); // Main loop delay
}
