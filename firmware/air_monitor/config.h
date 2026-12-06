#pragma once

#include <Arduino.h>

// 优先加载本地 secrets.h；未创建时回退到模板文件，保证仓库克隆后可直接编译检查
#if __has_include("secrets.h")
  #include "secrets.h"
#else
  #include "secrets.h.example"
#endif

// ==================== 引脚分配（ESP32-DevKit-32E 30-Pin）====================
// ZE08-CH2O 甲醛传感器 (UART2)
constexpr int PIN_ZE08_RX       = 4;
constexpr int PIN_ZE08_TX       = 2;

// SenseAir S8 CO2 传感器 (UART1)
constexpr int PIN_S8_RX         = 25;
constexpr int PIN_S8_TX         = 26;

// 2.4 寸 ST7789V 显示屏 (VSPI 4线) + D4184 MOS 管背光 PWM
constexpr int      PIN_TFT_MOSI       = 23;
constexpr int      PIN_TFT_SCLK       = 18;
constexpr int      PIN_TFT_CS         = 5;
constexpr int      PIN_TFT_DC         = 16;  // 对应开发板丝印 RX2
constexpr int      PIN_TFT_RST        = 17;  // 对应开发板丝印 TX2
constexpr int      PIN_TFT_BL         = 27;  // 接 D4184 模块 PWM/TRIG 触发端
constexpr uint32_t TFT_BL_PWM_FREQ    = 1000;  // 1 kHz：兼容光耦隔离与非隔离版 D4184 且无频闪
constexpr uint8_t  TFT_BL_PWM_CHANNEL = 7;

// FT6336U 电容触摸屏 (I2C0, 地址 0x38，由 LovyanGFX 独占)
constexpr int PIN_TOUCH_SDA     = 21;
constexpr int PIN_TOUCH_SCL     = 22;
constexpr int PIN_TOUCH_RST     = 33;
constexpr int PIN_TOUCH_INT     = 34;

// SHT41 (0x44) + SGP41 (0x59) 传感器总线 (独立硬件 I2C1 / Wire1，避免与触摸冲突)
constexpr int      PIN_SENSOR_I2C_SDA = 32;  // 开发板左侧丝印 D32
constexpr int      PIN_SENSOR_I2C_SCL = 13;  // 开发板左侧丝印 D13
constexpr uint32_t SENSOR_I2C_FREQ    = 100000;
constexpr uint8_t  SHT41_I2C_ADDR     = 0x44;
constexpr uint8_t  SGP41_I2C_ADDR     = 0x59;

// ==================== 显示与触摸微调参数 ====================
constexpr uint16_t SCREEN_WIDTH          = 240;
constexpr uint16_t SCREEN_HEIGHT         = 320;
constexpr uint8_t  DISPLAY_ROTATION      = 0;      // 竖屏，匹配 12 点钟最佳视角
constexpr bool     DISPLAY_INVERT        = false;  // 若画面黑底变白底反色，改为 true
constexpr uint8_t  TOUCH_OFFSET_ROTATION = 0;      // 若触摸方向镜像/颠倒，可调整 0~7

// ==================== 背光亮度档位与自动息屏 ====================
constexpr uint8_t       BL_LEVEL_HIGH           = 255;     // 100%
constexpr uint8_t       BL_LEVEL_MED            = 153;     // 60%
constexpr uint8_t       BL_LEVEL_LOW            = 51;      // 20%（兼作自动降暗亮度）
constexpr uint8_t       BL_LEVEL_OFF            = 0;       // 息屏
constexpr unsigned long SCREEN_DIM_TIMEOUT_MS   = 60000;   // 60 秒无操作自动降暗（0 表示关闭）
constexpr unsigned long SCREEN_SLEEP_TIMEOUT_MS = 180000;  // 3 分钟无操作自动息屏（0 表示关闭）

// ==================== 采样与网络参数 ====================
constexpr unsigned long SGP41_INTERVAL_MS       = 1000;  // Sensirion 气体指数算法严格要求 1 Hz
constexpr unsigned long SAMPLE_INTERVAL_MS      = 3000;  // CO2 / 甲醛采样与 HA 上报周期
constexpr unsigned long TOUCH_DEBOUNCE_MS       = 300;
constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 8000;
constexpr uint16_t      HTTP_TIMEOUT_MS         = 2000;
constexpr uint16_t      SGP41_CONDITIONING_SEC  = 10;    // SGP41 上电强制 NOx 预热 10 秒

// ==================== 空气质量分级阈值 ====================
constexpr int   CO2_WARN_PPM        = 1000;
constexpr int   CO2_DANGER_PPM      = 1500;
constexpr float HCHO_WARN_MGM3      = 0.05f;
constexpr float HCHO_DANGER_MGM3    = 0.08f;  // 国标 GB/T 18883-2022 限值 0.08 mg/m³
constexpr int   VOC_WARN_INDEX      = 150;    // 100 为室内基准；>150 偏高，>250 污染明显
constexpr int   VOC_DANGER_INDEX    = 250;
constexpr int   NOX_WARN_INDEX      = 20;     // 1 为干净室内基准；>20 出现油烟/尾气，>100 较重
constexpr int   NOX_DANGER_INDEX    = 100;
