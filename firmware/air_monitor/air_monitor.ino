#include <Arduino.h>

#include "config.h"
#include "display_driver.h"
#include "sensors.h"
#include "ha_client.h"
#include "ui.h"

namespace {
constexpr uint8_t BRIGHTNESS_LEVELS[] = {
  BL_LEVEL_HIGH,  // 100%
  BL_LEVEL_MED,   // 60%
  BL_LEVEL_LOW,   // 20%
  BL_LEVEL_OFF,   // 息屏
};
constexpr uint8_t BRIGHTNESS_COUNT = sizeof(BRIGHTNESS_LEVELS) / sizeof(BRIGHTNESS_LEVELS[0]);

LGFX          tft;
SensorData    sensorData;
bool          showMgM3          = true;
int           lastHttpCode      = 0;
uint8_t       brightnessIdx     = 0;
uint8_t       currentBrightness = BRIGHTNESS_LEVELS[0];
bool          screenAsleep      = false;
bool          screenAutoDimmed  = false;
unsigned long lastActivityMs    = 0;
unsigned long lastFastTickMs    = 0;
unsigned long lastSlowSampleMs  = 0;

void applyBacklight(uint8_t level) {
  currentBrightness = level;
  tft.setBrightness(level);
}

void refreshScreenIfAwake() {
  if (!screenAsleep) {
    uiUpdate(tft, sensorData, showMgM3, networkIsConnected(), lastHttpCode, currentBrightness);
  }
}

void wakeScreen(unsigned long now) {
  // 若用户此前手动切到了息屏档，唤醒时恢复到最高亮度；否则恢复用户原设定档位
  if (BRIGHTNESS_LEVELS[brightnessIdx] == BL_LEVEL_OFF) {
    brightnessIdx = 0;
  }
  screenAsleep     = false;
  screenAutoDimmed = false;
  lastActivityMs   = now;
  applyBacklight(BRIGHTNESS_LEVELS[brightnessIdx]);
  refreshScreenIfAwake();
  Serial.printf("[BL] Wake -> level=%u\n", currentBrightness);
}

void restoreFromAutoDimIfNeeded(unsigned long now) {
  lastActivityMs = now;
  if (screenAutoDimmed) {
    screenAutoDimmed = false;
    applyBacklight(BRIGHTNESS_LEVELS[brightnessIdx]);
    refreshScreenIfAwake();
    Serial.printf("[BL] Restore from dim -> level=%u\n", currentBrightness);
  }
}

void cycleBrightness(unsigned long now) {
  brightnessIdx    = (brightnessIdx + 1) % BRIGHTNESS_COUNT;
  uint8_t nextLvl  = BRIGHTNESS_LEVELS[brightnessIdx];
  screenAutoDimmed = false;
  lastActivityMs   = now;

  if (nextLvl == BL_LEVEL_OFF) {
    screenAsleep = true;
    applyBacklight(BL_LEVEL_OFF);
    Serial.println("[BL] Manual sleep");
  } else {
    screenAsleep = false;
    applyBacklight(nextLvl);
    refreshScreenIfAwake();
    Serial.printf("[BL] Level -> %u\n", currentBrightness);
  }
}

void updateBacklightTimeout(unsigned long now) {
  if (screenAsleep) {
    return;
  }

  unsigned long idleMs = now - lastActivityMs;

  if (SCREEN_SLEEP_TIMEOUT_MS > 0 && idleMs >= SCREEN_SLEEP_TIMEOUT_MS) {
    screenAsleep     = true;
    screenAutoDimmed = false;
    applyBacklight(BL_LEVEL_OFF);
    Serial.println("[BL] Auto sleep");
    return;
  }

  if (SCREEN_DIM_TIMEOUT_MS > 0 && !screenAutoDimmed &&
      idleMs >= SCREEN_DIM_TIMEOUT_MS && currentBrightness > BL_LEVEL_LOW) {
    screenAutoDimmed = true;
    applyBacklight(BL_LEVEL_LOW);
    refreshScreenIfAwake();
    Serial.printf("[BL] Auto dim -> %u\n", currentBrightness);
  }
}

void sampleAndUpload() {
  sensorsReadSlow(sensorData);
  lastHttpCode = networkUpload(sensorData);
  refreshScreenIfAwake();
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== DIY Air Quality Monitor Booting ===");

  uiInit(tft, currentBrightness);
  refreshScreenIfAwake();

  sensorsInit(sensorData);
  networkInit();

  // 立即完成首轮采样并对齐 1 Hz / 3 秒双节拍基准
  sensorsTick1Hz(sensorData);
  sampleAndUpload();
  unsigned long now = millis();
  lastActivityMs    = now;
  lastFastTickMs    = now;
  lastSlowSampleMs  = now;
}

void loop() {
  unsigned long now = millis();

  // 1. 严格 1 Hz 节拍：驱动 SHT41 温湿度采集 + SGP41 气体指数算法（息屏期间照常运行）
  if (now - lastFastTickMs >= SGP41_INTERVAL_MS) {
    if (now - lastFastTickMs >= SGP41_INTERVAL_MS * 2) {
      lastFastTickMs = now;
    } else {
      lastFastTickMs += SGP41_INTERVAL_MS;
    }
    sensorsTick1Hz(sensorData);
    refreshScreenIfAwake();
  }

  // 2. 慢节拍（3 秒）：读取 ZE08 + SenseAir S8 并上报 Home Assistant（息屏期间照常上报）
  if (now - lastSlowSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSlowSampleMs = now;
    sampleAndUpload();
  }

  // 3. 自动降暗 / 自动息屏管理
  updateBacklightTimeout(now);

  // 4. 非阻塞电容触摸交互
  switch (uiHandleTouch(tft, screenAsleep)) {
    case UiAction::Wake:
      wakeScreen(now);
      break;
    case UiAction::TouchActivity:
      restoreFromAutoDimIfNeeded(now);
      break;
    case UiAction::CycleBrightness:
      cycleBrightness(now);
      break;
    case UiAction::ToggleUnit:
      restoreFromAutoDimIfNeeded(now);
      showMgM3 = !showMgM3;
      refreshScreenIfAwake();
      break;
    case UiAction::Refresh:
      restoreFromAutoDimIfNeeded(now);
      sampleAndUpload();
      lastSlowSampleMs = millis();
      break;
    case UiAction::None:
    default:
      break;
  }

  delay(20);
}
