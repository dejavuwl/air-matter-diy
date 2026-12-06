# Air Matter DIY — ESP32 空气质量监测仪

基于 **ESP32-DevKit-32E**、**SenseAir S8（CO₂）**、**ZE08-CH2O（甲醛）** 和 **2.4 寸电容触摸屏（P024C128-CTP / ST7789V + FT6336U）** 的 DIY 桌面空气质量监测仪，支持本地实时触控仪表盘显示与 Home Assistant Webhook 上报。

## 目录结构

```text
air-matter-diy/
├── README.md
├── docs/
│   └── wiring.md                      # 硬件清单、接线表、FPC 排线与供电注意事项
└── firmware/
    └── air_monitor/
        ├── air_monitor.ino            # 主入口（初始化、定时采集、触摸事件分发）
        ├── config.h                   # 引脚映射、显示参数、阈值与采样间隔
        ├── secrets.h.example          # Wi-Fi 与 Home Assistant Webhook 配置模板
        ├── display_driver.h           # LovyanGFX (ST7789V + FT6336U) 驱动配置
        ├── sensors.h / sensors.cpp    # ZE08-CH2O 与 SenseAir S8 串口驱动
        ├── network.h / network.cpp    # Wi-Fi 连接与 Home Assistant JSON 上报
        └── ui.h / ui.cpp              # 局部无闪烁 UI 刷新与底部触控按钮
```

## 快速开始（Arduino IDE）

1. **安装开发板与依赖库**
   - 开发板：安装 `esp32`（Espressif Systems），选择 `ESP32 Dev Module`。
   - 库管理搜索并安装 **`LovyanGFX`**（作者 `lovyan03`）。
2. **填写本地隐私配置**
   ```bash
   cp firmware/air_monitor/secrets.h.example firmware/air_monitor/secrets.h
   ```
   编辑 `firmware/air_monitor/secrets.h`，填入真实的 `WIFI_SSID`、`WIFI_PASSWORD` 与 `HA_WEBHOOK_URL`（该文件已加入 `.gitignore`，不会提交到 Git）。
3. **打开并烧录**
   - 在 Arduino IDE 中打开 `firmware/air_monitor/air_monitor.ino`，选择对应串口编译上传。
4. **上电微调**
   - 若屏幕颜色反白：将 `config.h` 中的 `DISPLAY_INVERT` 改为 `true`。
   - 若触摸坐标与显示镜像/颠倒：调整 `config.h` 中的 `TOUCH_OFFSET_ROTATION`（`0~7`）。

## 交互说明

- **左下角 `Unit` 按钮**：切换甲醛显示单位（`mg/m³` / `ppm`，按 25°C 下 `1 ppm ≈ 1.23 mg/m³` 换算）。
- **右下角 `Refresh` 按钮**：立即触发一次传感器采样并上报 Home Assistant。
- **分级着色**：
  - CO₂：`< 1000 ppm` 绿色，`1000~1500 ppm` 黄色，`> 1500 ppm` 红色。
  - 甲醛：`≤ 0.05 mg/m³` 绿色，`0.05~0.08 mg/m³` 黄色，`> 0.08 mg/m³` 红色。

## 接线文档

详见 [docs/wiring.md](docs/wiring.md)。
