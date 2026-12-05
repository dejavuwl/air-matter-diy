#include <Arduino.h>

#include "config.h"
#include "display_driver.h"
#include "sensors.h"
#include "network.h"
#include "ui.h"

namespace {
LGFX          tft;
SensorData    sensorData;
bool          showMgM3         = true;
int           lastHttpCode     = 0;
unsigned long lastFastTickMs   = 0;
unsigned long lastSlowSampleMs = 0;

void sampleAndUpload() {
  sensorsReadSlow(sensorData);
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

  sensorsInit(sensorData);
  networkInit();

  // 立即完成首轮采样并对齐 1 Hz / 3 秒双节拍基准
  sensorsTick1Hz(sensorData);
  sampleAndUpload();
  unsigned long now = millis();
  lastFastTickMs    = now;
  lastSlowSampleMs  = now;
}

void loop() {
  unsigned long now = millis();

  // 1. 严格 1 Hz 节拍：驱动 SHT41 温湿度采集 + SGP41 气体指数算法
  if (now - lastFastTickMs >= SGP41_INTERVAL_MS) {
    // 若网络请求短暂拉长耗时，避免一次性补发多次导致节拍紊乱
    if (now - lastFastTickMs >= SGP41_INTERVAL_MS * 2) {
      lastFastTickMs = now;
    } else {
      lastFastTickMs += SGP41_INTERVAL_MS;
    }
    sensorsTick1Hz(sensorData);
    uiUpdate(tft, sensorData, showMgM3, networkIsConnected(), lastHttpCode);
  }

  // 2. 慢节拍（3 秒）：读取 ZE08 + SenseAir S8 并上报 Home Assistant
  if (now - lastSlowSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSlowSampleMs = now;
    sampleAndUpload();
  }

  // 3. 非阻塞电容触摸交互
  switch (uiHandleTouch(tft)) {
    case UiAction::ToggleUnit:
      showMgM3 = !showMgM3;
      uiUpdate(tft, sensorData, showMgM3, networkIsConnected(), lastHttpCode);
      break;
    case UiAction::Refresh:
      sampleAndUpload();
      lastSlowSampleMs = millis();
      break;
    case UiAction::None:
    default:
      break;
  }

  delay(20);
}
