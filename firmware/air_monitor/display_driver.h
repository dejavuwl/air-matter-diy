#pragma once

#include <LovyanGFX.hpp>
#include "config.h"

// LovyanGFX 驱动配置：2.4 寸裸屏 P024C128-CTP (ST7789V SPI + FT6336U I2C)
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel_instance;
  lgfx::Bus_SPI      _bus_instance;
  lgfx::Light_PWM    _light_instance;  // 经 D4184 MOS 管模块 PWM 调光
  lgfx::Touch_FT5x06 _touch_instance;  // 原生兼容 FT6336U (I2C 0x38)

public:
  LGFX(void) {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host    = SPI3_HOST;  // ESP32 上等价于 VSPI_HOST，兼容 ESP-IDF 5.x / Arduino-ESP32 3.x
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_TFT_SCLK;
      cfg.pin_mosi    = PIN_TFT_MOSI;
      cfg.pin_miso    = -1;
      cfg.pin_dc      = PIN_TFT_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs       = PIN_TFT_CS;
      cfg.pin_rst      = PIN_TFT_RST;
      cfg.pin_busy     = -1;
      cfg.panel_width  = SCREEN_WIDTH;
      cfg.panel_height = SCREEN_HEIGHT;
      cfg.offset_x     = 0;
      cfg.offset_y     = 0;
      cfg.invert       = DISPLAY_INVERT;
      cfg.rgb_order    = false;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = PIN_TFT_BL;
      cfg.invert      = false;
      cfg.freq        = TFT_BL_PWM_FREQ;
      cfg.pwm_channel = TFT_BL_PWM_CHANNEL;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    {
      auto cfg = _touch_instance.config();
      cfg.x_min           = 0;
      cfg.x_max           = SCREEN_WIDTH - 1;
      cfg.y_min           = 0;
      cfg.y_max           = SCREEN_HEIGHT - 1;
      cfg.pin_int         = PIN_TOUCH_INT;
      cfg.bus_shared      = false;
      cfg.offset_rotation = TOUCH_OFFSET_ROTATION;
      cfg.i2c_port        = 0;
      cfg.i2c_addr        = 0x38;
      cfg.pin_sda         = PIN_TOUCH_SDA;
      cfg.pin_scl         = PIN_TOUCH_SCL;
      cfg.freq            = 400000;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }
    setPanel(&_panel_instance);
  }
};
