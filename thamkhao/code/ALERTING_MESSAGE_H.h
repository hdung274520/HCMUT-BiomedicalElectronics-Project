#ifndef ALERTING_MESSAGE_H
#define ALERTING_MESSAGE_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// Chu kỳ gửi message cảnh báo: 5 giây/lần
#define ALERTING_MESSAGE_INTERVAL_MS 5000

class AlertingMessage {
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
      Serial.println("[AlertingMessage] WiFi chua ket noi, khong gui duoc canh bao.");
      return false;
    }

    if (webhookUrl == nullptr) {
      Serial.println("[AlertingMessage] Chua cau hinh Discord Webhook URL.");
      return false;
    }

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;

    bool ok = http.begin(client, webhookUrl);

    if (!ok) {
      Serial.println("[AlertingMessage] http.begin() that bai.");
      return false;
    }

    http.addHeader("Content-Type", "application/json");

    String payload = "{";
    payload += "\"content\":\"" + jsonEscape(message) + "\",";
    payload += "\"username\":\"ESP32 Posture Alert\"";
    payload += "}";

    int httpCode = http.POST(payload);

    Serial.print("[AlertingMessage] HTTP code: ");
    Serial.println(httpCode);

    bool success = false;

    if (httpCode >= 200 && httpCode < 300) {
      Serial.println("[AlertingMessage] Da gui canh bao len Discord.");
      success = true;
    } else {
      Serial.println("[AlertingMessage] Gui canh bao that bai.");
      Serial.println(http.getString());
    }

    http.end();

    return success;
  }

public:
  AlertingMessage() {
    webhookUrl = nullptr;
    lastSendTime = 0;
    firstSend = true;
  }

  void begin(const char* discordWebhookUrl) {
    webhookUrl = discordWebhookUrl;
    lastSendTime = 0;
    firstSend = true;

    Serial.println("[AlertingMessage] Khoi tao thanh cong.");
  }

  void resetTimer() {
    lastSendTime = 0;
    firstSend = true;
  }

  void update(bool isAlertingState) {
    if (!isAlertingState) {
      firstSend = true;
      return;
    }

    unsigned long now = millis();

    if (firstSend || now - lastSendTime >= ALERTING_MESSAGE_INTERVAL_MS) {
      firstSend = false;
      lastSendTime = now;

      sendDiscordMessage("Dang ngoi sai tu the");
    }
  }
};

#endif