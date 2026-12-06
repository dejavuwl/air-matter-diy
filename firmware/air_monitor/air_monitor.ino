#include <Arduino.h>

#include "config.h"
#include "display_driver.h"
#include "sensors.h"
#include "network.h"
#include "ui.h"

namespace {
LGFX          tft;
SensorData    sensorData;
bool          showMgM3     = true;
int           lastHttpCode = 0;
unsigned long lastSampleMs = 0;

void sampleAndUpload() {
  sensorsRead(sensorData);
  lastHttpCode = networkUpload(sensorData);
  uiUpdate(tft, sensorData, showMgM3, networkIsConnected(), lastHttpCode);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== DIY Air Quality Monitor Booting ===");

  uiInit(tft);
  uiUpdate(tft, sensorData, showMgM3, false, 0);

  sensorsInit();
  networkInit();

  sampleAndUpload();
  lastSampleMs = millis();
}

void loop() {
  // 1. 定时采样并上报 Home Assistant
  if (millis() - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = millis();
    sampleAndUpload();
  }

  // 2. 非阻塞电容触摸交互
  switch (uiHandleTouch(tft)) {
    case UiAction::ToggleUnit:
      showMgM3 = !showMgM3;
      uiUpdate(tft, sensorData, showMgM3, networkIsConnected(), lastHttpCode);
      break;
    case UiAction::Refresh:
      sampleAndUpload();
      lastSampleMs = millis();
      break;
    case UiAction::None:
    default:
      break;
  }

  delay(20);
}
