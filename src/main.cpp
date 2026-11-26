#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SPI.h>
#include <SD.h>

bool remotePermit = true;
#include "network_task.h"
LiquidCrystal_I2C screen(0x27, 16, 2);
DHT dht(25, DHT22);
constexpr unsigned long SAMPLE_MS = 2200;
constexpr float THRESHOLD = 27;
bool cardReady = false;

void showLine(uint8_t row, const char* text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16.16s", text);
  screen.setCursor(0, row);
  screen.print(line);
}
void logSample(float value) {
  if (!cardReady || !isfinite(value)) return;
  File journal = SD.open("/samples.csv", FILE_APPEND);
  if (!journal) return;
  journal.printf("%.1f\n", value);
  journal.close();
  Serial.printf("SD /samples.csv: %.1f\n", value);
}

float readSensor() {
  return dht.readTemperature();
}

void driveOutput(bool active, bool previous) {
  digitalWrite(26, active ? LOW : HIGH);
}

void showReading(float value, bool active) {
  char text[25];
  if (!isfinite(value)) {
    showLine(0, "SENSOR ERROR");
  } else {
    snprintf(text, sizeof(text), "TEMP: %.1f C", value);
    showLine(0, text);
  }
  showLine(1, active ? "OUT: ON" : "OUT: OFF");
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(26, OUTPUT);
  digitalWrite(26, HIGH);
  Wire.setPins(33, 32);
  screen.init();
  screen.backlight();
  SPI.begin(18, 19, 23);
  cardReady = SD.begin(5);
  Serial.printf("SD: %s\n", cardReady ? "ready" : "failed");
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
    const bool active = isfinite(value) && (value >= THRESHOLD) && remotePermit;
    if (active && !previousActive) ++eventCount;
    driveOutput(active, previousActive);
    previousActive = active;
    showReading(value, active);
  logSample(value);
  }
  const bool active = previousActive;
  const int angle = 0;
  networkTick(networkValue(value, eventCount, active, angle), now);
  delay(5);
}
