#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "mqtt_telemetry.h"

constexpr uint8_t PIN_PIR = 25;
constexpr uint8_t PIN_BUZZER = 26;
constexpr uint8_t PIN_SDA = 33;
constexpr uint8_t PIN_SCL = 32;
constexpr unsigned long BEEP_MS = 180;

constexpr bool ENABLE_MQTT = false;
constexpr char MQTT_TOPIC[] = "";  // Enter the individual topic from the examiner.

LiquidCrystal_I2C lcd(0x27, 16, 2);
MqttTelemetry telemetry;
bool previousMotion = false;
unsigned long motionCount = 0;

void showMotion(bool motion) {
  lcd.setCursor(0, 0);
  lcd.print(motion ? "MOTION: YES     " : "MOTION: NO      ");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  Wire.setPins(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  showMotion(false);

  if (ENABLE_MQTT) {
    telemetry.begin(MQTT_TOPIC);
  }
}

void loop() {
  const bool motion = digitalRead(PIN_PIR) == HIGH;
  if (motion != previousMotion) {
    if (motion) {
      ++motionCount;
      tone(PIN_BUZZER, 1800, BEEP_MS);
    }

    showMotion(motion);
    Serial.printf("motion=%d, count=%lu\n", motion ? 1 : 0, motionCount);
    previousMotion = motion;
  }

  if (ENABLE_MQTT) {
    telemetry.tick(motionCount);
  }
  delay(20);
}
