#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

bool remotePermit = true;
#include "network_task.h"
Adafruit_ILI9341 screen(16, 17, -1);
constexpr unsigned long SAMPLE_MS = 180;
constexpr float THRESHOLD = 60;
constexpr int OPEN_ANGLE = 90;

void setAngle(int angle) {
  // A 20 ms frame, 0.5 ms through 2.4 ms HIGH for 0 through 180 degrees.
  const unsigned long pulse = 500 + 1900UL * constrain(angle, 0, 180) / 180;
  ledcWrite(4, pulse * 65535UL / 20000);
}

void showLine(uint8_t row, const char* text) {
  screen.fillRect(0, row * 30, 240, 26, ILI9341_BLACK);
  screen.setCursor(4, row * 30 + 5);
  screen.setTextColor(ILI9341_WHITE);
  screen.print(text);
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
  setAngle(active ? OPEN_ANGLE : 0);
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
  ledcSetup(4, 50, 16);
  ledcAttachPin(26, 4);
  setAngle(0);
  SPI.begin(18, 19, 23);
  screen.begin();
  screen.setTextSize(2);
  screen.fillScreen(ILI9341_BLACK);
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
  const int angle = active ? OPEN_ANGLE : 0;
  networkTick(networkValue(value, eventCount, active, angle), now);
  delay(5);
}
