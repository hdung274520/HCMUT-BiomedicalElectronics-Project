#include <Arduino.h>
#include <WiFi.h>
#include "WaitingMessage.h"

// =======================
// WIFI + DISCORD CONFIG
// =======================

const char* WIFI_SSID = "Msonn";
const char* WIFI_PASSWORD = "Mson1111";
const char* DISCORD_WEBHOOK_URL = "https://discord.com/api/webhooks/1483121868176228442/ExAlxo2In9na9i5aUuo--8ivZETb0t8ITb015RT61EjAmL2Oe2va7omg7vZVeDo6Bv0u";

// =======================
// OBJECT
// =======================

WaitingMessage waitingMessage;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Dang ket noi WiFi");

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 15000) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected.");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Ket noi WiFi that bai.");
  }
}