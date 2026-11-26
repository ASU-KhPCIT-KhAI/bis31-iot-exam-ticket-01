#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

bool remotePermit = true;
#include "network_task.h"
LiquidCrystal_I2C screen(0x27, 16, 2);
constexpr unsigned long SAMPLE_MS = 180;
constexpr float THRESHOLD = 50;

void showLine(uint8_t row, const char* text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16.16s", text);
  screen.setCursor(0, row);
  screen.print(line);
}
float readSensor() {
  digitalWrite(27, LOW);
  delayMicroseconds(2);
  digitalWrite(27, HIGH);
  delayMicroseconds(10);
  digitalWrite(27, LOW);
  const unsigned long pulse = pulseIn(25, HIGH, 28000);
  return pulse ? pulse / 58.0f : NAN;
}

void driveOutput(bool active, bool previous) {
  if (active && !previous) tone(26, 1800, 180);
}

void showReading(float value, bool active) {
  char text[25];
  if (!isfinite(value)) {
    showLine(0, "SENSOR ERROR");
  } else {
    snprintf(text, sizeof(text), "DIST: %.1f cm", value);
    showLine(0, text);
  }
  showLine(1, active ? "OUT: ON" : "OUT: OFF");
}

void setup() {
  Serial.begin(115200);
  pinMode(27, OUTPUT);
  pinMode(25, INPUT);
  pinMode(26, OUTPUT);
  digitalWrite(26, LOW);
  Wire.setPins(33, 32);
  screen.init();
  screen.backlight();
  showLine(0, "Waiting...");
  networkSetup();
  if (ENABLE_NETWORK_TASK) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin("Wokwi-GUEST", "", 6);
  }
}

void loop() {
  static unsigned long lastSample = 0;
  static unsigned long eventCount = 0;
  static bool previousActive = false;
  static float value = NAN;
  const unsigned long now = millis();
  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    value = readSensor();
    const bool active = isfinite(value) && (value < THRESHOLD) && remotePermit;
    if (active && !previousActive) ++eventCount;
    driveOutput(active, previousActive);
    previousActive = active;
    showReading(value, active);

  }
  const bool active = previousActive;
  const int angle = 0;
  networkTick(networkValue(value, eventCount, active, angle), now);
  delay(5);
}
