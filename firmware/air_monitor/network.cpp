#include "network.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include "config.h"

void networkInit() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("[WiFi] Connecting");
  unsigned long startMs = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < WIFI_CONNECT_TIMEOUT_MS) {
    delay(200);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Connected, IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\n[WiFi] Timeout, running in offline mode");
  }
}

bool networkIsConnected() {
  return WiFi.status() == WL_CONNECTED;
}

int networkUpload(const SensorData& data) {
  if (!networkIsConnected()) {
    return 0;
  }

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.begin(HA_WEBHOOK_URL);
  http.addHeader("Content-Type", "application/json");

  String payload = "{";
  payload += "\"co2_ppm\":" + String(data.co2_ppm) + ",";
  payload += "\"hcho_ppm\":" + String(data.hcho_ppm, 3);
  payload += "}";

  int code = http.POST(payload);
  Serial.printf("[HA] HTTP POST: %d | payload=%s\n", code, payload.c_str());
  http.end();
  return code;
}
