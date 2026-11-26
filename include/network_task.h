#include <PubSubClient.h>

constexpr bool ENABLE_NETWORK_TASK = false;
constexpr char MQTT_TOPIC[] = "";
WiFiClient mqttTransport;
PubSubClient mqtt(mqttTransport);

float networkValue(float current, unsigned long count, bool active, int angle) {
  return current;
}

void networkSetup() {
  mqtt.setServer("broker.emqx.io", 1883);
  mqtt.setSocketTimeout(1);
}

void networkTick(float value, unsigned long now) {
  static unsigned long lastAttempt = 0;
  static unsigned long lastPublish = 0;
  static bool firstAttempt = true;
  static float previous = NAN;
  if (!ENABLE_NETWORK_TASK || !MQTT_TOPIC[0] || WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected()) {
    if (!firstAttempt && now - lastAttempt < 5000) return;
    lastAttempt = now;
    firstAttempt = false;
    uint32_t hash = 2166136261u;
    for (const char* c = MQTT_TOPIC; *c; ++c) {
      hash = (hash ^ static_cast<uint8_t>(*c)) * 16777619u;
    }
    char id[26];
    snprintf(id, sizeof(id), "bis31-%08lX", static_cast<unsigned long>(hash));
    if (!mqtt.connect(id)) return;
    previous = NAN;
  }
  if (!mqtt.loop()) return;
  if (!isfinite(value)) return;
  if (isfinite(previous) && fabsf(value - previous) < 0.05f && now - lastPublish < 5000) return;
  char payload[32];
  snprintf(payload, sizeof(payload), "%.1f", value);
  if (mqtt.publish(MQTT_TOPIC, payload, false)) {
    previous = value;
    lastPublish = now;
    Serial.printf("MQTT %s = %s\n", MQTT_TOPIC, payload);
  }
}
