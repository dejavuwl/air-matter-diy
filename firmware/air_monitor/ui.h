#pragma once

#include <Arduino.h>
#include "display_driver.h"
#include "sensors.h"

enum class UiAction {
  None,
  Wake,             // 息屏状态下点击任意处唤醒（不误触按钮）
  TouchActivity,    // 亮屏时点击非按钮区域（用于重置自动息屏/恢复降暗）
  CycleBrightness,  // 点击顶部栏循环切换亮度：100% -> 60% -> 20% -> 息屏
  ToggleUnit,       // 点击左下 Unit 切换甲醛单位
  Refresh,          // 点击右下 Refresh 立即采样并上报
};

void     uiInit(LGFX& tft, uint8_t initialBrightness);
void     uiUpdate(LGFX& tft, const SensorData& data, bool showMgM3,
                  bool wifiConnected, int lastHttpCode, uint8_t brightness);
UiAction uiHandleTouch(LGFX& tft, bool screenAsleep);
