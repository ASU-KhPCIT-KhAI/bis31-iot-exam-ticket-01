#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <DHT.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

bool remotePermit = true;
#include "network_task.h"
Adafruit_ILI9341 screen(16, 17, -1);
DHT dht(25, DHT22);
constexpr unsigned long SAMPLE_MS = 2200;
constexpr float THRESHOLD = 65;

void showLine(uint8_t row, const char* text) {
  screen.fillRect(0, row * 30, 240, 26, ILI9341_BLACK);
  screen.setCursor(4, row * 30 + 5);
  screen.setTextColor(ILI9341_WHITE);
  screen.print(text);
}
void showClock() {
  struct tm local;
  if (!getLocalTime(&local, 10)) {
    showLine(2, "NTP: waiting");
    return;
  }
  char clockText[24];
  strftime(clockText, sizeof(clockText), "%H:%M UTC", &local);
  showLine(2, clockText);
}

float readSensor() {
  return dht.readHumidity();
}

void driveOutput(bool active, bool previous) {
  if (active && !previous) tone(26, 1800, 180);
}

void showReading(float value, bool active) {
  char text[25];
  if (!isfinite(value)) {
    showLine(0, "SENSOR ERROR");
  } else {
    snprintf(text, sizeof(text), "HUM: %.1f %", value);
    showLine(0, text);
  }
  showLine(1, active ? "OUT: ON" : "OUT: OFF");
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(26, OUTPUT);
  digitalWrite(26, LOW);
  SPI.begin(18, 19, 23);
  screen.begin();
  screen.setTextSize(2);
  screen.fillScreen(ILI9341_BLACK);
  showLine(0, "Waiting...");
  networkSetup();
  if (true) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin("Wokwi-GUEST", "", 6);
    configTime(0, 0, "pool.ntp.org");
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
    const bool active = isfinite(value) && (value >= THRESHOLD) && remotePermit;
    if (active && !previousActive) ++eventCount;
    driveOutput(active, previousActive);
    previousActive = active;
    showReading(value, active);
  showClock();
  }
  const bool active = previousActive;
  const int angle = 0;
  networkTick(networkValue(value, eventCount, active, angle), now);
  delay(5);
}
