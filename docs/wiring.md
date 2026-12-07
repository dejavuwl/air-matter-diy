# 硬件清单与接线指南

## 1. 全元件总接线图

> 下图汇总全部 7 个模块（`ESP32-DevKit-32E`、`P024C128-CTP` + `FPC-20P`、`D4184` + `33Ω` 电阻、`SenseAir S8`、`ZE08-CH2O`、`SHT41`、`SGP41`），与 [config.h](../firmware/air_monitor/config.h) 完全一致。

```mermaid
flowchart LR
  subgraph PWR["供电总览（仅接 ESP32 Type-C 5V/2A）"]
    V5["5V 总线（ESP32 VIN / 扩展板 5V）"]
    V3["3.3V 总线（ESP32 3V3）"]
    GND["GND 公共地线"]
  end

  subgraph ESP["ESP32-DevKit-32E (30-Pin)"]
    direction TB
    E_SPI["VSPI: D23(MOSI) / D18(SCK) / D5(CS)<br/>RX2(16=DC) / TX2(17=RST)"]
    E_I2C0["I2C0 触摸: D21(SDA) / D22(SCL)<br/>D33(RST) / D34(INT)"]
    E_BL["PWM 背光: D27 (1 kHz)"]
    E_UART1["UART1 CO2: D25(RX) / D26(TX)"]
    E_UART2["UART2 甲醛: D4(RX) / D2(TX)"]
    E_I2C1["I2C1 Wire1: D32(SDA) / D13(SCL)"]
  end

  subgraph DISP["2.4寸屏 + FPC-20P 绿板（左对齐 Pin 1~16）"]
    F_SPI["Pin 3(MOSI) / 4(SCK) / 5(CS)<br/>10(RS) / 6(RST)"]
    F_CTP["Pin 13(SDA) / 14(SCL)<br/>11(RST) / 12(INT)"]
    F_PWR["Pin 2+15(3V3短接) / Pin 1+16(GND短接)"]
    F_BL["Pin 7(BL_A) / Pin 8(BL_K)"]
  end

  subgraph MOS["D4184 MOS 管模块 + 限流电阻"]
    D_IN["PWM/TRIG + GND<br/>DC+(5V) + DC-(GND)"]
    D_RES["OUT+ ── 33Ω 金属膜电阻 ──► BL_A<br/>OUT- ──────────────────► BL_K"]
  end

  subgraph S8["SenseAir S8 (CO2)"]
    S8_P["5V / GND<br/>TX -> D25 | RX <- D26"]
  end

  subgraph ZE08["ZE08-CH2O (甲醛)"]
    ZE_P["5V / GND<br/>TXD -> D4 | RXD <- D2"]
  end

  subgraph SENS_I2C["Wire1 并联环境传感器 (3.3V)"]
    SHT["SHT41 (0x44)<br/>VCC/GND/SDA/SCL"]
    SGP["SGP41 (0x59)<br/>VCC/GND/SDA/SCL"]
  end

  E_SPI --> F_SPI
  E_I2C0 --> F_CTP
  E_BL --> D_IN
  D_IN --> D_RES --> F_BL
  E_UART1 <--> S8_P
  E_UART2 <--> ZE_P
  E_I2C1 <--> SHT
  E_I2C1 <--> SGP

  V5 -.-> D_IN
  V5 -.-> S8_P
  V5 -.-> ZE_P
  V3 -.-> F_PWR
  V3 -.-> SHT
  V3 -.-> SGP
  GND -.-> F_PWR
```

---

## 2. 硬件清单

| 模块 | 型号 / 规格 | 通信接口 | 供电要求 |
| :--- | :--- | :--- | :--- |
| 主控板 | `ESP32-DevKit-32E`（30-Pin，4MB Flash，无 PSRAM） | — | Type-C 5V/2A |
| 触摸屏 | `P024C128-CTP` 2.4 寸裸屏（`240×320`，`ST7789V` + `FT6336U`，16P 0.5mm FPC） | 4 线 SPI + I2C0 (`0x38`) | 逻辑 **3.3V**；背光 4 并联 LED (`2.8~3.2V`, `60~80mA`) |
| 排线转接板 | 通用 `FPC-20P 0.5mm` 转 2.54mm 排针 | — | — |
| CO₂ 传感器 | `SenseAir S8` | UART1 Modbus (9600 bps) | **5V**（逻辑 3.3V 兼容） |
| 甲醛传感器 | `ZE08-CH2O` | UART2 主动上报 (9600 bps) | **5V**（逻辑 3.3V 兼容） |
| 气体传感器 | `Sensirion SGP41`（VOC + NOx） | I2C1 / `Wire1` (`0x59`) | **3.3V**（典型电流 ~3mA） |
| 温湿度传感器 | `Sensirion SHT41` | I2C1 / `Wire1` (`0x44`) | **3.3V**（微安级） |
| 背光驱动模块 | `D4184` 场效应管模块 + `33Ω`（或 `39Ω`/`47Ω`）金属膜电阻 | PWM (`GPIO27`, `1 kHz`) | 功率端 **5V**，触发端 3.3V |
| 扩展板（可选） | `ESP32 Expansion Board V1.2`（30-Pin） | — | 建议走 ESP32 Type-C 供电 |

---

## 3. FPC-20P 转接板排线对齐（关键！）

- 屏幕为 **16-Pin** 排线，转接板为 **20-Pin** 座子。
- **屏幕正面朝上、排线朝下**时，排线从左到右对应规格书 `Pin 1 ~ Pin 16`。
- 插入 20P 下接座时**必须紧贴最左侧对齐第 1 脚**，空出右侧 `17~20` 脚。
- **不依赖扩展板直连时**，可在绿板背面做两处短接合并电源：
  - `Pin 2` + `Pin 15` → 合并为 1 根 `3V3`
  - `Pin 1` + `Pin 16` → 合并为 1 根 `GND`
- **上电前自检**：万用表打二极管档，红表笔点 `Pin 7 (BL_A)`、黑表笔点 `Pin 8 (BL_K)`，若对准正确，背光会微亮。

---

## 4. 完整引脚映射表（与 `firmware/air_monitor/config.h` 一致）

### 4.1 串口传感器（保持原有接线不变）

| 传感器 | 传感器引脚 | ESP32 丝印 (GPIO) | 备注 |
| :--- | :--- | :--- | :--- |
| **ZE08-CH2O** | `TXD` | `D4` (`GPIO4`) | `HCHOSerial` RX |
| **ZE08-CH2O** | `RXD` | `D2` (`GPIO2`) | `HCHOSerial` TX（固件已禁用 GPIO2 LED 闪烁） |
| **SenseAir S8** | `TX` | `D25` (`GPIO25`) | `S8Serial` RX |
| **SenseAir S8** | `RX` | `D26` (`GPIO26`) | `S8Serial` TX |

### 4.2 I2C 传感器总线（`Wire1` 独立硬件 I2C1，并联 SHT41 + SGP41）

> **为什么不用 `D21/D22`？**  
> `LovyanGFX` 独占硬件 `I2C0`（`GPIO21/22`）驱动触摸芯片 FT6336U。将 SHT41 与 SGP41 放到独立硬件 `I2C1`（`Wire1`）上可彻底避免与 `LovyanGFX` 底层 I2C 驱动冲突。

| 传感器 | 模块引脚 | ESP32 丝印 (GPIO) | 说明 |
| :--- | :--- | :--- | :--- |
| **SHT41 (`0x44`) + SGP41 (`0x59`)** | `VCC` / `VIN` | `3V3` | 并联接 3.3V（若为二合一模块仅需接一组 4 线） |
| **SHT41 + SGP41** | `GND` | `GND` | 共地 |
| **SHT41 + SGP41** | `SDA` | `D32` (`GPIO32`) | `Wire1` SDA（开发板左侧，无启动电平冲突） |
| **SHT41 + SGP41** | `SCL` | `D13` (`GPIO13`) | `Wire1` SCL（开发板左侧，模块通常自带 4.7k~10kΩ 上拉） |

### 4.3 2.4 寸显示屏 & 电容触摸（绿色转接板 `Pin 1 ~ 16`）

| 绿板引脚 | 屏幕信号 | ESP32 丝印 (GPIO) | 说明 |
| :---: | :--- | :--- | :--- |
| `2 + 15` | `VCC` + `CTP_VCC` | `3V3` | **严禁接 5V** |
| `1 + 16` | `GND` + `CTP_GND` | `GND` | 共地 |
| `7` | `BL_A`（背光正极） | 经 `33Ω` 限流电阻接 D4184 **`OUT+`** | ⚠️ **不可省略限流电阻**（详见 4.4 节） |
| `8` | `BL_K`（背光负极） | 接 D4184 **`OUT-`** | 由 `GPIO27` 输出 1 kHz PWM 调光 |
| `3` | `SDA` (MOSI) | `D23` (`GPIO23`) | VSPI MOSI |
| `4` | `SCK` | `D18` (`GPIO18`) | VSPI SCLK |
| `5` | `CS` | `D5` (`GPIO5`) | VSPI CS |
| `10` | `RS` (DC) | `RX2` (`GPIO16`) | 避开 ZE08 占用的 D4 |
| `6` | `RESET` | `TX2` (`GPIO17`) | 屏幕硬件复位 |
| `9` | `NC` | 悬空 | 不接 |
| `13` | `CTP_SDA` | `D21` (`GPIO21`) | 触摸 I2C0 SDA |
| `14` | `CTP_SCL` | `D22` (`GPIO22`) | 触摸 I2C0 SCL |
| `11` | `CTP_RST` | `D33` (`GPIO33`) | 触摸芯片复位 |
| `12` | `CTP_INT` | `D34` (`GPIO34`) | 触摸中断（仅输入脚） |

### 4.4 D4184 场效应管背光 PWM 调光接线图与电阻选型

```text
  ESP32-DevKit-32E                     D4184 MOS 管模块                      FPC-20P 绿板
 ┌────────────────┐                 ┌────────────────────┐                 ┌──────────────┐
 │                │                 │                    │   ┌─────────┐   │              │
 │  D27 (GPIO27) ─┼────────────────►│ PWM/TRIG      OUT+ ├───┤ 33Ω 电阻 ├──►│ Pin 7 (BL_A) │
 │                │                 │                    │   └─────────┘   │              │
 │  GND ──────────┼────────┬───────►│ 控制端 GND    OUT- ├────────────────►│ Pin 8 (BL_K) │
 │                │        │        │                    │                 │              │
 │  5V (VIN) ─────┼────────┼───────►│ DC+ / VIN+         │                 │              │
 │                │        └───────►│ DC- / VIN-         │                 │              │
 └────────────────┘                 └────────────────────┘                 └──────────────┘
```

- **接线要点**：
  1. D4184 为低侧 N-MOS 开关，模块内部 `OUT+` 与 `DC+` 直通，MOS 管控制 `OUT-` 通断；`DC+` 必须接 **5V**（不要接 3.3V，避免光耦/栅极欠压导通不充分）。
  2. D4184 不具备限流功能，**必须在 `OUT+` 与 `Pin 7 (BL_A)` 之间串联限流电阻**（接在 `OUT-` 与 `Pin 8` 之间电气等效，但建议串在正极 `BL_A` 侧，便于排查测量）。
  3. 固件 `TFT_BL_PWM_FREQ` 已设为 **`1000 Hz`**，同时兼容 PC817 光耦隔离版和非隔离版 D4184，全档位线性调光且无肉眼频闪。

- **金属膜电阻选型参考（5V 供电，背光 LED 压降约 3.0V）**：

| 电阻阻值 | 100% 亮度电流 | 电阻功耗 | 1W 金属膜 | 1/4W 金属膜 | 适用效果 |
| :---: | :---: | :---: | :--- | :--- | :--- |
| **`33Ω`（推荐）** | ~61 mA | ~0.12~0.15 W | 单颗直接用，几乎不发热 | 单颗可用（微温）；若追求完全不热可用 **两颗 `68Ω` 并联（34Ω）** | 规格书额定亮度，白天最通透 |
| **`39Ω`** | ~51 mA | ~0.10 W | 单颗直接用 | 单颗直接用，温升很低 | 亮度与发热量最均衡 |
| **`47Ω`** | ~43 mA | ~0.09 W | 单颗直接用 | 单颗直接用 | 桌面日常柔和舒适 |
| **`100Ω`** | ~20 mA | ~0.04 W | 单颗直接用 | 单颗直接用 | 夜间床头低亮专用 |

---

## 5. 供电、扩展板与外壳安装安全提醒

1. **禁止用 ESP32 GPIO 直接驱动背光**：背光电流 60~80mA，远超单个 GPIO 安全上限（≤20mA）。
2. **保护 SGP41 与 SHT41 感测面**：
   - SGP41 芯片顶面有白色 PTFE 透气膜，**切勿用手按压、涂胶或遮挡**。
   - SHT41 对热源极其敏感（温升 1°C 会让相对湿度偏低约 3%~5% RH），装进 3D 打印外壳时务必把 **SHT41、SGP41、ZE08、S8 放在底部进风的独立隔热仓**，尽可能远离 ESP32 与屏幕背光。
3. **使用 `ESP32 Expansion Board V1.2` 时**：
   - 左上角最左 4 列红针为 **5V**，下排与右上区域红针为 **3.3V**，插 3.3V 外设前建议用万用表复测。
   - 请直接给 ESP32 的 **Type-C 口接 5V/2A 电源**，不要使用扩展板左下角的 6~9V DC 圆口，以免 AMS1117 线性稳压发烫烤热传感器。
