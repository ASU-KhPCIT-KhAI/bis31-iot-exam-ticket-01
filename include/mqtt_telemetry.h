#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>

class MqttTelemetry {
 public:
  void begin(const char* topic) {
    if (topic[0] == '\0') {
      Serial.println("MQTT disabled: enter your assigned topic.");
      return;
    }

    topic_ = topic;
    uint32_t topicHash = 2166136261u;
    for (const char* cursor = topic; *cursor != '\0'; ++cursor) {
      topicHash = (topicHash ^ static_cast<uint8_t>(*cursor)) * 16777619u;
    }
    snprintf(clientId_, sizeof(clientId_), "bis31-%08lX",
             static_cast<unsigned long>(topicHash));
    socket_.setConnectionTimeout(1000);
    mqtt_.setServer("broker.emqx.io", 1883);
    mqtt_.setSocketTimeout(1);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin("Wokwi-GUEST", "", 6);
  }

  void tick(unsigned long count) {
    if (topic_ == nullptr || WiFi.status() != WL_CONNECTED) {
      return;
    }

    if (!mqtt_.connected()) {
      const unsigned long now = millis();
      if (attempted_ && now - lastAttempt_ < 5000) {
        return;
      }
      attempted_ = true;
      lastAttempt_ = now;
      if (!mqtt_.connect(clientId_)) {
        Serial.printf("MQTT connection state: %d\n", mqtt_.state());
        return;
      }
      published_ = false;
      Serial.println("MQTT connected");
    }

    if (!mqtt_.loop() || (published_ && count == lastCount_)) {
      return;
    }

    char payload[16];
    snprintf(payload, sizeof(payload), "%lu", count);
    if (mqtt_.publish(topic_, payload, false)) {
      published_ = true;
      lastCount_ = count;
      Serial.printf("MQTT sent %s to %s\n", payload, topic_);
    }
  }

 private:
  WiFiClient socket_;
  PubSubClient mqtt_{socket_};
  const char* topic_ = nullptr;
  char clientId_[24] = {};
  unsigned long lastAttempt_ = 0;
  unsigned long lastCount_ = 0;
  bool attempted_ = false;
  bool published_ = false;
};
