# Air Matter DIY — ESP32 空气质量监测仪

基于 **ESP32-DevKit-32E** 的 DIY 桌面六合一空气质量监测仪，支持本地实时触控仪表盘显示与 Home Assistant Webhook 上报：

- **CO₂**：`SenseAir S8`（NDIR 红外，UART Modbus）
- **甲醛 (HCHO)**：`ZE08-CH2O`（电化学，UART 主动上报，结合实测温度换算 `mg/m³`）
- **VOC / NOx 指数**：`Sensirion SGP41`（MOx 气体传感器，1 Hz 官方 Gas Index Algorithm）
- **温湿度**：`Sensirion SHT41`（高精度温湿度，同步为 SGP41 提供实时温湿度补偿）
- **显示与触控**：2.4 寸电容触摸裸屏 `P024C128-CTP`（`ST7789V` SPI + `FT6336U` I2C + `D4184` MOS 管 1 kHz PWM 背光调光）

## 目录结构

```text
air-matter-diy/
├── README.md
├── docs/
│   └── wiring.md                      # 硬件清单、接线表、FPC 排线、I2C 双总线与外壳安装提醒
└── firmware/
    └── air_monitor/
        ├── air_monitor.ino            # 主入口（1 Hz 气体算法节拍 + 3 秒慢采样上报 + 触控分发）
        ├── config.h                   # 引脚映射、显示参数、阈值与采样间隔
        ├── secrets.h.example          # Wi-Fi 与 Home Assistant Webhook 配置模板
        ├── display_driver.h           # LovyanGFX (ST7789V + FT6336U) 驱动配置
        ├── sensors.h / sensors.cpp    # ZE08-CH2O、SenseAir S8、SHT41、SGP41 驱动与指数算法
        ├── network.h / network.cpp    # Wi-Fi 连接与 Home Assistant JSON 上报
        └── ui.h / ui.cpp              # 240×320 六指标单页局部无闪烁刷新与触控按钮
```

## 快速开始（Arduino IDE）

1. **安装开发板与依赖库**
   - 开发板：安装 `esp32`（Espressif Systems），选择 `ESP32 Dev Module`。
   - 库管理依次搜索并安装以下 4 个库（提示安装依赖如 `Sensirion Core` 时点全部安装）：
     1. **`LovyanGFX`**（作者 `lovyan03`）
     2. **`Sensirion I2C SGP41`**（作者 `Sensirion`）
     3. **`Sensirion I2C SHT4x`**（作者 `Sensirion`，代码同时兼容 v0.x 与 v1.x）
     4. **`Sensirion Gas Index Algorithm`**（作者 `Sensirion`）
2. **填写本地隐私配置**
   ```bash
   cp firmware/air_monitor/secrets.h.example firmware/air_monitor/secrets.h
   ```
   编辑 `firmware/air_monitor/secrets.h`，填入真实的 `WIFI_SSID`、`WIFI_PASSWORD` 与 `HA_WEBHOOK_URL`（该文件已加入 `.gitignore`，不会提交到 Git）。
3. **打开并烧录**
   - 在 Arduino IDE 中打开 `firmware/air_monitor/air_monitor.ino`，选择对应串口编译上传。
   - **容错说明**：若尚未接上 SHT41 或 SGP41，开机自动检测并跳过，其余传感器与屏幕仍正常运行。
4. **上电微调**
   - 若屏幕颜色反白：将 `config.h` 中的 `DISPLAY_INVERT` 改为 `true`。
   - 若触摸坐标与显示镜像/颠倒：调整 `config.h` 中的 `TOUCH_OFFSET_ROTATION`（`0~7`）。

## 交互与数值说明

- **点击顶部标题栏（`AIR MON / BL 100%`）**：循环切换背光亮度档位 **`100% → 60% → 20% → 息屏`**。
- **自动降暗 / 息屏与轻触唤醒**：
  - 无操作 **60 秒** 自动降暗至 `20%`，无操作 **3 分钟** 自动息屏（均可在 `config.h` 调整或设为 `0` 关闭），降低背光发热对 SHT41 与 ZE08 的干扰并延长背光寿命。
  - 息屏期间传感器 1 Hz 采样与 Home Assistant 上报照常运行；**轻触屏幕任意位置即可立即唤醒**（不会误触底部按钮）。
- **左下角 `Unit` 按钮**：切换甲醛显示单位（`mg/m³` / `ppm`，SHT41 在线时按实测温度动态换算，否则默认 25°C）。
- **右下角 `Refresh` 按钮**：立即触发一次慢传感器采样并上报 Home Assistant。
- **SGP41 预热期提示**：
  - 上电前 **10 秒**：NOx 卡片显示 `Warm Xs`（官方强制 conditioning 阶段）。
  - 随后约 **45 秒**：气体指数算法处于 blackout 稳定期，界面显示 `Init...`，HA 字段上报 `null` 避免污染历史曲线；稳定后输出 `1~500`。
- **分级着色**：
  - CO₂：`< 1000 ppm` 绿，`1000~1500` 黄，`> 1500` 红。
  - 甲醛：`≤ 0.05 mg/m³` 绿，`0.05~0.08` 黄，`> 0.08` 红。
  - VOC Index：`≤ 150` 绿，`151~250` 黄，`> 250` 红（`100` 为室内常态基准）。
  - NOx Index：`≤ 20` 绿，`21~100` 黄，`> 100` 红（`1` 为干净空气基准）。

## Home Assistant Webhook JSON 格式

```json
{
  "co2_ppm": 650,
  "hcho_ppm": 0.015,
  "hcho_mgm3": 0.018,
  "temperature_c": 24.50,
  "humidity_rh": 48.20,
  "voc_index": 102,
  "nox_index": 1,
  "sraw_voc": 31240,
  "sraw_nox": 15820
}
```

> 兼容原有 `co2_ppm` 与 `hcho_ppm` 字段；新增字段在传感器未接入或预热期返回 `null`。

## 接线文档

详见 [docs/wiring.md](docs/wiring.md)。
