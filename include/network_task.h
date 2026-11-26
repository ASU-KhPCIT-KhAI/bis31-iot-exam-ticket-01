#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "trusted_roots.h"

constexpr bool ENABLE_NETWORK_TASK = false;
constexpr char WRITE_API_KEY[] = "";

float networkValue(float current, unsigned long, bool, int) {
  return current;
}

void networkSetup() {}

void networkTick(float value, unsigned long now) {
  static unsigned long lastSend = 0;
  static bool sent = false;
  if (!ENABLE_NETWORK_TASK || !WRITE_API_KEY[0] ||
      WiFi.status() != WL_CONNECTED || time(nullptr) < 1700000000 || !isfinite(value)) {
    return;
  }
  if (sent && now - lastSend < 20000) return;
  lastSend = now;
  sent = true;
  WiFiClientSecure secure;
  secure.setCACert(THINGSPEAK_ROOTS);
  secure.setHandshakeTimeout(3);
  HTTPClient http;
  http.setConnectTimeout(3000);
  http.setTimeout(3000);
  if (!http.begin(secure, "https://api.thingspeak.com/update")) return;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.addHeader("THINGSPEAKAPIKEY", WRITE_API_KEY);
  const int status = http.POST("field1=" + String(value, 1));
  const long entry = status == 200 ? http.getString().toInt() : 0;
  Serial.printf("ThingSpeak HTTP=%d entry=%ld\n", status, entry);
  http.end();
}
