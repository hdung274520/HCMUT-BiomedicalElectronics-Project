#ifndef WAITING_MESSAGE_H
#define WAITING_MESSAGE_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// Chu kỳ gửi message Waiting: 10 giây/lần
#define WAITING_MESSAGE_INTERVAL_MS 10000

class WaitingMessage {
private:
  const char* webhookUrl;
  unsigned long lastSendTime;
  bool firstSend;

  String jsonEscape(const String& input) {
    String output = "";

    for (unsigned int i = 0; i < input.length(); i++) {
      char c = input.charAt(i);

      if (c == '\"') {
        output += "\\\"";
      } else if (c == '\\') {
        output += "\\\\";
      } else if (c == '\n') {
        output += "\\n";
      } else if (c == '\r') {
        output += "\\r";
      } else if (c == '\t') {
        output += "\\t";
      } else {
        output += c;
      }
    }

    return output;
  }

  bool sendDiscordMessage(const String& message) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[WaitingMessage] WiFi chua ket noi, khong gui duoc Waiting.");
      return false;
    }

    if (webhookUrl == nullptr) {
      Serial.println("[WaitingMessage] Chua cau hinh Discord Webhook URL.");
      return false;
    }

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;

    bool ok = http.begin(client, webhookUrl);

    if (!ok) {
      Serial.println("[WaitingMessage] http.begin() that bai.");
      return false;
    }

    http.addHeader("Content-Type", "application/json");

    String payload = "{";
    payload += "\"content\":\"" + jsonEscape(message) + "\",";
    payload += "\"username\":\"ESP32 Waiting Status\"";
    payload += "}";

    int httpCode = http.POST(payload);

    Serial.print("[WaitingMessage] HTTP code: ");
    Serial.println(httpCode);

    bool success = false;

    if (httpCode >= 200 && httpCode < 300) {
      Serial.println("[WaitingMessage] Da gui message Waiting len Discord.");
      success = true;
    } else {
      Serial.println("[WaitingMessage] Gui Waiting that bai.");
      Serial.println(http.getString());
    }

    http.end();

    return success;
  }

public:
  WaitingMessage() {
    webhookUrl = nullptr;
    lastSendTime = 0;
    firstSend = true;
  }

  void begin(const char* discordWebhookUrl) {
    webhookUrl = discordWebhookUrl;
    lastSendTime = 0;
    firstSend = true;

    Serial.println("[WaitingMessage] Khoi tao thanh cong.");
  }

  void resetTimer() {
    lastSendTime = 0;
    firstSend = true;
  }

  void update(bool isWaitingState) {
    if (!isWaitingState) {
      return;
    }

    unsigned long now = millis();

    if (firstSend || now - lastSendTime >= WAITING_MESSAGE_INTERVAL_MS) {
      firstSend = false;
      lastSendTime = now;

      sendDiscordMessage("Waiting");
    }
  }
};

#endif








