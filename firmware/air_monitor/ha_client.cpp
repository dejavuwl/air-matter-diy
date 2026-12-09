#include "ha_client.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include "config.h"

namespace {
void appendFloatOrNull(String& json, const char* key, bool valid, float value, unsigned int decimals) {
  json += ",\"";
  json += key;
  json += "\":";
  if (valid && !isnan(value)) {
    json += String(value, decimals);
  } else {
    json += "null";
  }
}

void appendIntOrNull(String& json, const char* key, bool valid, long value) {
  json += ",\"";
  json += key;
  json += "\":";
  if (valid) {
    json += String(value);
  } else {
    json += "null";
  }
}
}  // namespace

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

  // 保留原有 co2_ppm / hcho_ppm 字段兼容旧 HA 配置，新增字段未就绪时上报 null
  String payload = "{";
  payload += "\"co2_ppm\":" + String(data.co2_ppm) + ",";
  payload += "\"hcho_ppm\":" + String(data.hcho_ppm, 3u);
  appendFloatOrNull(payload, "hcho_mgm3", data.hcho_valid, hchoPpmToMgM3(data.hcho_ppm, data), 3);
  appendFloatOrNull(payload, "temperature_c", data.sht_valid, data.temperature_c, 2);
  appendFloatOrNull(payload, "humidity_rh", data.sht_valid, data.humidity_rh, 2);
  appendIntOrNull(payload, "voc_index", data.voc_index_valid, data.voc_index);
  appendIntOrNull(payload, "nox_index", data.nox_index_valid, data.nox_index);
  appendIntOrNull(payload, "sraw_voc", data.sraw_voc_valid, data.sraw_voc);
  appendIntOrNull(payload, "sraw_nox", data.sraw_nox_valid, data.sraw_nox);
  payload += "}";

  int code = http.POST(payload);
  Serial.printf("[HA] HTTP POST: %d | payload=%s\n", code, payload.c_str());
  http.end();
  return code;
}
