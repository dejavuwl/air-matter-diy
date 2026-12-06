#include "ui.h"

#include "config.h"

namespace {
constexpr uint16_t COLOR_BG        = 0x0821;
constexpr uint16_t COLOR_HEADER    = 0x10A4;
constexpr uint16_t COLOR_CARD      = 0x18E5;
constexpr uint16_t COLOR_LABEL     = 0x9CF3;
constexpr uint16_t COLOR_MUTED     = 0x7BEF;
constexpr uint16_t COLOR_CYAN      = 0x5EBF;
constexpr uint16_t COLOR_BTN_UNIT  = 0x2968;
constexpr uint16_t COLOR_BTN_SYNC  = 0x1C71;

// 触控交互区域（240x320 6 指标单页布局）
constexpr uint16_t HEADER_TOUCH_Y_MAX = 34;  // 顶部栏点击区域（略向下拓宽，更易点按）
constexpr uint16_t BTN_Y_MIN          = 278;
constexpr uint16_t BTN_Y_MAX          = 314;
constexpr uint16_t BTN_UNIT_X_MIN     = 10;
constexpr uint16_t BTN_UNIT_X_MAX     = 116;
constexpr uint16_t BTN_SYNC_X_MIN     = 124;
constexpr uint16_t BTN_SYNC_X_MAX     = 230;

unsigned long lastTouchMs = 0;

void drawStaticUI(LGFX& tft) {
  tft.fillScreen(COLOR_BG);

  // 顶部标题栏 (y: 0..30)，点击整条顶部栏可循环切换背光亮度
  tft.fillRect(0, 0, SCREEN_WIDTH, 30, COLOR_HEADER);
  tft.setTextColor(TFT_WHITE, COLOR_HEADER);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_left);
  tft.drawString("AIR MON", 10, 15);

  // Row 1: 温度 & 湿度胶囊卡片 (y: 36..72)
  tft.fillRoundRect(10, 36, 106, 36, 8, COLOR_CARD);
  tft.fillRoundRect(124, 36, 106, 36, 8, COLOR_CARD);
  tft.setTextColor(COLOR_LABEL, COLOR_CARD);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_left);
  tft.drawString("T", 18, 54);
  tft.drawString("RH", 132, 54);

  // Row 2: CO2 主卡片 (y: 78..138)
  tft.fillRoundRect(10, 78, 220, 60, 10, COLOR_CARD);
  tft.setTextColor(COLOR_LABEL, COLOR_CARD);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(top_left);
  tft.drawString("CO2", 20, 88);
  tft.setTextColor(COLOR_MUTED, COLOR_CARD);
  tft.drawString("ppm", 20, 110);

  // Row 3: 甲醛主卡片 (y: 144..204)
  tft.fillRoundRect(10, 144, 220, 60, 10, COLOR_CARD);
  tft.setTextColor(COLOR_LABEL, COLOR_CARD);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(top_left);
  tft.drawString("HCHO", 20, 154);

  // Row 4: VOC & NOx 双列卡片 (y: 210..270)
  tft.fillRoundRect(10, 210, 106, 60, 10, COLOR_CARD);
  tft.fillRoundRect(124, 210, 106, 60, 10, COLOR_CARD);
  tft.setTextColor(COLOR_LABEL, COLOR_CARD);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(top_center);
  tft.drawString("VOC Idx", 63, 215);
  tft.drawString("NOx Idx", 177, 215);

  // Row 5: 底部触控按钮 (y: 278..314)
  tft.fillRoundRect(BTN_UNIT_X_MIN, BTN_Y_MIN, 106, 36, 8, COLOR_BTN_UNIT);
  tft.setTextColor(TFT_WHITE, COLOR_BTN_UNIT);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_center);
  tft.drawString("Unit", 63, 296);

  tft.fillRoundRect(BTN_SYNC_X_MIN, BTN_Y_MIN, 106, 36, 8, COLOR_BTN_SYNC);
  tft.setTextColor(TFT_WHITE, COLOR_BTN_SYNC);
  tft.drawString("Refresh", 177, 296);
}

void drawGasIndexCell(LGFX& tft, int cardX, bool sensorPresent, uint16_t condRemain,
                      bool indexValid, int32_t indexVal, int warnThresh, int dangerThresh) {
  tft.fillRect(cardX + 6, 234, 94, 30, COLOR_CARD);
  tft.setTextDatum(middle_center);
  int centerX = cardX + 53;
  int centerY = 250;

  if (!sensorPresent) {
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextColor(COLOR_MUTED, COLOR_CARD);
    tft.drawString("--", centerX, centerY);
    return;
  }

  if (condRemain > 0) {
    char buf[12];
    snprintf(buf, sizeof(buf), "Warm %us", static_cast<unsigned>(condRemain));
    tft.setFont(&fonts::Font2);
    tft.setTextColor(TFT_YELLOW, COLOR_CARD);
    tft.drawString(buf, centerX, centerY);
    return;
  }

  if (!indexValid) {
    tft.setFont(&fonts::Font2);
    tft.setTextColor(COLOR_CYAN, COLOR_CARD);
    tft.drawString("Init...", centerX, centerY);
    return;
  }

  uint32_t color = TFT_GREEN;
  if (indexVal > dangerThresh)    color = TFT_RED;
  else if (indexVal > warnThresh) color = TFT_YELLOW;

  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(color, COLOR_CARD);
  tft.drawString(String(indexVal), centerX, centerY);
}
}  // namespace

void uiInit(LGFX& tft, uint8_t initialBrightness) {
  // 硬件复位电容触摸芯片 FT6336U
  pinMode(PIN_TOUCH_RST, OUTPUT);
  digitalWrite(PIN_TOUCH_RST, LOW);
  delay(20);
  digitalWrite(PIN_TOUCH_RST, HIGH);
  delay(50);

  tft.init();
  tft.setRotation(DISPLAY_ROTATION);
  tft.setBrightness(initialBrightness);
  drawStaticUI(tft);
}

void uiUpdate(LGFX& tft, const SensorData& data, bool showMgM3,
              bool wifiConnected, int lastHttpCode, uint8_t brightness) {
  // 1. 顶部亮度档位 + 网络与上报状态
  uint8_t blPct = static_cast<uint8_t>((static_cast<uint16_t>(brightness) * 100 + 127) / 255);
  char blBuf[12];
  snprintf(blBuf, sizeof(blBuf), "BL %u%%", static_cast<unsigned>(blPct));
  tft.fillRect(80, 3, 78, 24, COLOR_HEADER);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_center);
  tft.setTextColor(COLOR_CYAN, COLOR_HEADER);
  tft.drawString(blBuf, 119, 15);

  tft.fillRect(160, 3, 74, 24, COLOR_HEADER);
  tft.setTextDatum(middle_right);
  if (wifiConnected) {
    tft.setTextColor(lastHttpCode == 200 ? TFT_GREEN : TFT_YELLOW, COLOR_HEADER);
    tft.drawString(lastHttpCode == 200 ? "HA OK" : "WiFi OK", 230, 15);
  } else {
    tft.setTextColor(TFT_RED, COLOR_HEADER);
    tft.drawString("NO WiFi", 230, 15);
  }

  // 2. SHT41 温度 & 湿度
  tft.fillRect(34, 40, 76, 28, COLOR_CARD);
  tft.fillRect(156, 40, 68, 28, COLOR_CARD);
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextDatum(middle_right);
  if (data.sht_valid) {
    char tBuf[12];
    char hBuf[12];
    snprintf(tBuf, sizeof(tBuf), "%.1fC", data.temperature_c);
    snprintf(hBuf, sizeof(hBuf), "%.1f%%", data.humidity_rh);
    tft.setTextColor(TFT_WHITE, COLOR_CARD);
    tft.drawString(tBuf, 108, 54);
    tft.setTextColor(COLOR_CYAN, COLOR_CARD);
    tft.drawString(hBuf, 222, 54);
  } else {
    tft.setTextColor(COLOR_MUTED, COLOR_CARD);
    tft.drawString("--", 108, 54);
    tft.drawString("--", 222, 54);
  }

  // 3. CO2 数值
  uint32_t co2Color = TFT_GREEN;
  if (!data.co2_valid)                    co2Color = COLOR_MUTED;
  else if (data.co2_ppm > CO2_DANGER_PPM) co2Color = TFT_RED;
  else if (data.co2_ppm > CO2_WARN_PPM)   co2Color = TFT_YELLOW;

  tft.fillRect(86, 86, 136, 44, COLOR_CARD);
  tft.setFont(&fonts::FreeSansBold18pt7b);
  tft.setTextColor(co2Color, COLOR_CARD);
  tft.setTextDatum(middle_right);
  tft.drawString(data.co2_valid ? String(data.co2_ppm) : "--", 218, 108);

  // 4. 甲醛单位与数值
  tft.fillRect(18, 174, 68, 22, COLOR_CARD);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(COLOR_MUTED, COLOR_CARD);
  tft.setTextDatum(top_left);
  tft.drawString(showMgM3 ? "mg/m3" : "ppm", 20, 176);

  float hchoMgM3   = hchoPpmToMgM3(data.hcho_ppm, data);
  float displayVal = showMgM3 ? hchoMgM3 : data.hcho_ppm;

  uint32_t hchoColor = TFT_GREEN;
  if (!data.hcho_valid)                  hchoColor = COLOR_MUTED;
  else if (hchoMgM3 > HCHO_DANGER_MGM3)  hchoColor = TFT_RED;
  else if (hchoMgM3 > HCHO_WARN_MGM3)    hchoColor = TFT_YELLOW;

  tft.fillRect(86, 152, 136, 44, COLOR_CARD);
  tft.setFont(&fonts::FreeSansBold18pt7b);
  tft.setTextColor(hchoColor, COLOR_CARD);
  tft.setTextDatum(middle_right);
  if (data.hcho_valid) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%.3f", displayVal);
    tft.drawString(buf, 218, 174);
  } else {
    tft.drawString("--", 218, 174);
  }

  // 5. SGP41 VOC & NOx 指数
  drawGasIndexCell(tft, 10, data.sgp41_present, 0,
                   data.voc_index_valid, data.voc_index, VOC_WARN_INDEX, VOC_DANGER_INDEX);
  drawGasIndexCell(tft, 124, data.sgp41_present, data.sgp41_cond_remain,
                   data.nox_index_valid, data.nox_index, NOX_WARN_INDEX, NOX_DANGER_INDEX);
}

UiAction uiHandleTouch(LGFX& tft, bool screenAsleep) {
  uint16_t tx = 0;
  uint16_t ty = 0;
  if (!tft.getTouch(&tx, &ty)) {
    return UiAction::None;
  }

  unsigned long now = millis();
  if (now - lastTouchMs <= TOUCH_DEBOUNCE_MS) {
    return UiAction::None;
  }
  lastTouchMs = now;

  Serial.printf("[Touch] x=%u, y=%u (asleep=%d)\n", tx, ty, screenAsleep ? 1 : 0);

  // 息屏状态下点击任意位置仅负责唤醒，不误触发底部或顶部按钮
  if (screenAsleep) {
    return UiAction::Wake;
  }

  if (ty <= HEADER_TOUCH_Y_MAX) {
    return UiAction::CycleBrightness;
  }

  if (ty >= BTN_Y_MIN && ty <= BTN_Y_MAX) {
    if (tx >= BTN_UNIT_X_MIN && tx <= BTN_UNIT_X_MAX) {
      return UiAction::ToggleUnit;
    }
    if (tx >= BTN_SYNC_X_MIN && tx <= BTN_SYNC_X_MAX) {
      return UiAction::Refresh;
    }
  }

  return UiAction::TouchActivity;
}
