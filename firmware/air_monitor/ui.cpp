#include "ui.h"

#include "config.h"

namespace {
constexpr uint16_t COLOR_BG        = 0x0821;
constexpr uint16_t COLOR_HEADER    = 0x10A4;
constexpr uint16_t COLOR_CARD      = 0x18E5;
constexpr uint16_t COLOR_LABEL     = 0x9CF3;
constexpr uint16_t COLOR_MUTED     = 0x7BEF;
constexpr uint16_t COLOR_BTN_UNIT  = 0x2968;
constexpr uint16_t COLOR_BTN_SYNC  = 0x1C71;

// 底部触控按钮区域
constexpr uint16_t BTN_Y_MIN       = 265;
constexpr uint16_t BTN_Y_MAX       = 307;
constexpr uint16_t BTN_UNIT_X_MIN  = 12;
constexpr uint16_t BTN_UNIT_X_MAX  = 114;
constexpr uint16_t BTN_SYNC_X_MIN  = 126;
constexpr uint16_t BTN_SYNC_X_MAX  = 228;

unsigned long lastTouchMs = 0;

void drawStaticUI(LGFX& tft) {
  tft.fillScreen(COLOR_BG);

  // 顶部标题栏
  tft.fillRect(0, 0, SCREEN_WIDTH, 36, COLOR_HEADER);
  tft.setTextColor(TFT_WHITE, COLOR_HEADER);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_left);
  tft.drawString("AIR MONITOR", 12, 18);

  // CO2 卡片
  tft.fillRoundRect(12, 48, 216, 95, 10, COLOR_CARD);
  tft.setTextColor(COLOR_LABEL, COLOR_CARD);
  tft.setTextDatum(top_left);
  tft.drawString("CO2 (ppm)", 24, 58);

  // 甲醛卡片
  tft.fillRoundRect(12, 155, 216, 95, 10, COLOR_CARD);

  // 底部按钮
  tft.fillRoundRect(BTN_UNIT_X_MIN, BTN_Y_MIN, 102, 42, 8, COLOR_BTN_UNIT);
  tft.setTextColor(TFT_WHITE, COLOR_BTN_UNIT);
  tft.setTextDatum(middle_center);
  tft.drawString("Unit", 63, 286);

  tft.fillRoundRect(BTN_SYNC_X_MIN, BTN_Y_MIN, 102, 42, 8, COLOR_BTN_SYNC);
  tft.setTextColor(TFT_WHITE, COLOR_BTN_SYNC);
  tft.drawString("Refresh", 177, 286);
}
}  // namespace

void uiInit(LGFX& tft) {
  // 硬件复位电容触摸芯片 FT6336U
  pinMode(PIN_TOUCH_RST, OUTPUT);
  digitalWrite(PIN_TOUCH_RST, LOW);
  delay(20);
  digitalWrite(PIN_TOUCH_RST, HIGH);
  delay(50);

  tft.init();
  tft.setRotation(DISPLAY_ROTATION);
  drawStaticUI(tft);
}

void uiUpdate(LGFX& tft, const SensorData& data, bool showMgM3, bool wifiConnected, int lastHttpCode) {
  // 1. 顶部网络与上报状态
  tft.fillRect(130, 4, 106, 28, COLOR_HEADER);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_right);
  if (wifiConnected) {
    tft.setTextColor(lastHttpCode == 200 ? TFT_GREEN : TFT_YELLOW, COLOR_HEADER);
    tft.drawString(lastHttpCode == 200 ? "HA OK" : "WiFi OK", 230, 18);
  } else {
    tft.setTextColor(TFT_RED, COLOR_HEADER);
    tft.drawString("NO WiFi", 230, 18);
  }

  // 2. CO2 数值
  uint32_t co2Color = TFT_GREEN;
  if (!data.co2_valid)                 co2Color = COLOR_MUTED;
  else if (data.co2_ppm > CO2_DANGER_PPM) co2Color = TFT_RED;
  else if (data.co2_ppm > CO2_WARN_PPM)   co2Color = TFT_YELLOW;

  tft.fillRect(20, 80, 200, 52, COLOR_CARD);
  tft.setFont(&fonts::FreeSansBold24pt7b);
  tft.setTextColor(co2Color, COLOR_CARD);
  tft.setTextDatum(middle_center);
  tft.drawString(data.co2_valid ? String(data.co2_ppm) : "--", 120, 108);

  // 3. 甲醛标题与数值
  tft.fillRect(20, 162, 200, 80, COLOR_CARD);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(COLOR_LABEL, COLOR_CARD);
  tft.setTextDatum(top_left);
  tft.drawString(showMgM3 ? "HCHO (mg/m3)" : "HCHO (ppm)", 24, 165);

  float hchoMgM3   = data.hcho_ppm * HCHO_PPM_TO_MGM3;
  float displayVal = showMgM3 ? hchoMgM3 : data.hcho_ppm;

  uint32_t hchoColor = TFT_GREEN;
  if (!data.hcho_valid)                  hchoColor = COLOR_MUTED;
  else if (hchoMgM3 > HCHO_DANGER_MGM3)  hchoColor = TFT_RED;
  else if (hchoMgM3 > HCHO_WARN_MGM3)    hchoColor = TFT_YELLOW;

  tft.setFont(&fonts::FreeSansBold24pt7b);
  tft.setTextColor(hchoColor, COLOR_CARD);
  tft.setTextDatum(middle_center);
  if (data.hcho_valid) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%.3f", displayVal);
    tft.drawString(buf, 120, 214);
  } else {
    tft.drawString("--", 120, 214);
  }
}

UiAction uiHandleTouch(LGFX& tft) {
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

  Serial.printf("[Touch] x=%u, y=%u\n", tx, ty);

  if (ty >= BTN_Y_MIN && ty <= BTN_Y_MAX) {
    if (tx >= BTN_UNIT_X_MIN && tx <= BTN_UNIT_X_MAX) {
      return UiAction::ToggleUnit;
    }
    if (tx >= BTN_SYNC_X_MIN && tx <= BTN_SYNC_X_MAX) {
      return UiAction::Refresh;
    }
  }

  return UiAction::None;
}
