#pragma once

#include <Arduino.h>
#include "display_driver.h"
#include "sensors.h"

enum class UiAction {
  None,
  ToggleUnit,
  Refresh,
};

void     uiInit(LGFX& tft);
void     uiUpdate(LGFX& tft, const SensorData& data, bool showMgM3, bool wifiConnected, int lastHttpCode);
UiAction uiHandleTouch(LGFX& tft);
