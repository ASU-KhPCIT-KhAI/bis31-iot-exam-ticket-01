#pragma once
#include <Arduino.h>
#include <Wire.h>

// PCF8574 backpack: RS=P0, E=P2, backlight=P3, data=P4...P7.
class Lcd1602 {
 public:
  void begin() {
    delay(50);
    nibble(0x30, false); delay(5);
    nibble(0x30, false); delay(5);
    nibble(0x30, false); delay(1);
    nibble(0x20, false);
    send(0x28, false);
    send(0x0C, false);
    send(0x01, false);
    delay(2);
    send(0x06, false);
  }

  void line(uint8_t row, const char* text) {
    send(row == 0 ? 0x80 : 0xC0, false);
    size_t length = strlen(text);
    for (size_t i = 0; i < 16; ++i) send(i < length ? text[i] : ' ', true);
  }

 private:
  void expander(uint8_t value) {
    Wire.beginTransmission(0x27);
    Wire.write(value | 0x08);
    Wire.endTransmission();
  }

  void nibble(uint8_t value, bool data) {
    value = (value & 0xF0) | (data ? 0x01 : 0x00);
    expander(value | 0x04);
    expander(value);
  }

  void send(uint8_t value, bool data) {
    nibble(value, data);
    nibble(value << 4, data);
  }
};
