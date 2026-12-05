#include "sensors.h"

#include <HardwareSerial.h>
#include <Wire.h>
#include <SensirionI2CSgp41.h>
#include <VOCGasIndexAlgorithm.h>
#include <NOxGasIndexAlgorithm.h>

// 兼容 Sensirion I2C SHT4x 新版 (v1.x: SensirionI2cSht4x.h) 与旧版 (v0.x: SensirionI2CSht4x.h)
#if __has_include(<SensirionI2cSht4x.h>)
  #include <SensirionI2cSht4x.h>
  #define SHT4X_USE_V1_API 1
#else
  #include <SensirionI2CSht4x.h>
  #define SHT4X_USE_V1_API 0
#endif

#include "config.h"

namespace {
HardwareSerial HCHOSerial(2);
HardwareSerial S8Serial(1);

#if SHT4X_USE_V1_API
SensirionI2cSht4x sht4x;
#else
SensirionI2CSht4x sht4x;
#endif

SensirionI2CSgp41    sgp41;
VOCGasIndexAlgorithm vocAlgorithm;
NOxGasIndexAlgorithm noxAlgorithm;

// Sensirion SGP41 默认温湿度补偿值（50% RH, 25°C）
constexpr uint16_t DEFAULT_COMP_RH = 0x8000;
constexpr uint16_t DEFAULT_COMP_T  = 0x6666;

uint16_t modbusCRC(const uint8_t* buf, uint16_t len) {
  uint16_t crc = 0xFFFF;
  for (uint16_t pos = 0; pos < len; pos++) {
    crc ^= static_cast<uint16_t>(buf[pos]);
    for (int i = 0; i < 8; i++) {
      if (crc & 0x0001) {
        crc = (crc >> 1) ^ 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

bool probeI2cDevice(TwoWire& wire, uint8_t addr) {
  wire.beginTransmission(addr);
  return wire.endTransmission() == 0;
}

uint16_t rhToSgp41Ticks(float rhPercent) {
  float clamped = constrain(rhPercent, 0.0f, 100.0f);
  return static_cast<uint16_t>(clamped * 65535.0f / 100.0f);
}

uint16_t tempToSgp41Ticks(float tempC) {
  float clamped = constrain(tempC, -45.0f, 130.0f);
  return static_cast<uint16_t>((clamped + 45.0f) * 65535.0f / 175.0f);
}
}  // namespace

void sensorsInit(SensorData& data) {
  // 1. 串口传感器
  HCHOSerial.begin(9600, SERIAL_8N1, PIN_ZE08_RX, PIN_ZE08_TX);
  S8Serial.begin(9600, SERIAL_8N1, PIN_S8_RX, PIN_S8_TX);
  Serial.println("[Sensors] ZE08 & SenseAir S8 UART initialized");

  // 2. 独立硬件 I2C1 (Wire1) 给 SHT41 + SGP41，与 LovyanGFX 触摸屏 I2C0 物理隔离
  Wire1.begin(PIN_SENSOR_I2C_SDA, PIN_SENSOR_I2C_SCL, SENSOR_I2C_FREQ);
  delay(20);

  // 3. 检测并初始化 SHT41 (0x44)
  data.sht_present = probeI2cDevice(Wire1, SHT41_I2C_ADDR);
  if (data.sht_present) {
#if SHT4X_USE_V1_API
    sht4x.begin(Wire1, SHT41_I2C_ADDR);
#else
    sht4x.begin(Wire1);
#endif
    sht4x.softReset();
    delay(10);
    Serial.println("[Sensors] SHT41 detected on Wire1 (0x44)");
  } else {
    Serial.println("[Sensors] SHT41 not found on Wire1 (0x44), using default T/RH compensation");
  }

  // 4. 检测并初始化 SGP41 (0x59)
  data.sgp41_present = probeI2cDevice(Wire1, SGP41_I2C_ADDR);
  if (data.sgp41_present) {
    sgp41.begin(Wire1);
    data.sgp41_cond_remain = SGP41_CONDITIONING_SEC;

    uint16_t serialNumber[3] = {0, 0, 0};
    uint16_t err = sgp41.getSerialNumber(serialNumber, 3);
    if (err == 0) {
      Serial.printf("[Sensors] SGP41 detected on Wire1 (0x59), SN=0x%04X%04X%04X\n",
                    serialNumber[0], serialNumber[1], serialNumber[2]);
    } else {
      Serial.printf("[Sensors] SGP41 detected (0x59), getSerialNumber err=%u\n", err);
    }
  } else {
    Serial.println("[Sensors] SGP41 not found on Wire1 (0x59)");
  }
}

// 每秒调用 1 次：读取 SHT41 -> 实时温湿度补偿 SGP41 -> 更新 VOC / NOx 指数
void sensorsTick1Hz(SensorData& data) {
  uint16_t compRh = DEFAULT_COMP_RH;
  uint16_t compT  = DEFAULT_COMP_T;

  // 1. 读取 SHT41 温湿度
  if (data.sht_present) {
    float temp = NAN;
    float rh   = NAN;
    auto err   = sht4x.measureHighPrecision(temp, rh);
    if (err == 0 && !isnan(temp) && !isnan(rh)) {
      data.temperature_c = temp;
      data.humidity_rh   = rh;
      data.sht_valid     = true;
      compRh             = rhToSgp41Ticks(rh);
      compT              = tempToSgp41Ticks(temp);
    } else {
      Serial.printf("[SHT41] measure error=%d\n", static_cast<int>(err));
    }
  }

  // 2. 读取 SGP41 并喂给 Sensirion Gas Index Algorithm
  if (!data.sgp41_present) {
    return;
  }

  uint16_t srawVoc = 0;
  uint16_t srawNox = 0;
  uint16_t err     = 0;

  if (data.sgp41_cond_remain > 0) {
    // 上电前 10 秒：强制执行 NOx 预热，期间仅返回 sraw_voc
    err = sgp41.executeConditioning(compRh, compT, srawVoc);
    if (err == 0) {
      data.sgp41_cond_remain--;
      data.sraw_voc       = srawVoc;
      data.sraw_voc_valid = true;
      data.voc_index      = vocAlgorithm.process(srawVoc);
      data.voc_index_valid = (data.voc_index > 0);
    } else {
      Serial.printf("[SGP41] conditioning error=%u\n", err);
    }
  } else {
    err = sgp41.measureRawSignals(compRh, compT, srawVoc, srawNox);
    if (err == 0) {
      data.sraw_voc        = srawVoc;
      data.sraw_nox        = srawNox;
      data.sraw_voc_valid  = true;
      data.sraw_nox_valid  = true;
      data.voc_index       = vocAlgorithm.process(srawVoc);
      data.nox_index       = noxAlgorithm.process(srawNox);
      data.voc_index_valid = (data.voc_index > 0);
      data.nox_index_valid = (data.nox_index > 0);
    } else {
      Serial.printf("[SGP41] measure error=%u\n", err);
    }
  }
}

// 理想气体换算（甲醛分子量 30.026 g/mol，1 atm）：若 SHT41 有效则按实测温度换算，否则按 25°C
float hchoPpmToMgM3(float ppm, const SensorData& data) {
  float tempC = data.sht_valid ? data.temperature_c : 25.0f;
  return ppm * (365.91f / (tempC + 273.15f));
}

// 读取 ZE08-CH2O 主动上报帧（9 字节），排空旧帧只取最新有效值
float readZE08() {
  float latestPpm = -1.0f;

  while (HCHOSerial.available() >= 9) {
    if (HCHOSerial.peek() != 0xFF) {
      HCHOSerial.read();
      continue;
    }

    uint8_t buf[9];
    HCHOSerial.readBytes(buf, 9);

    if (buf[0] == 0xFF && buf[1] == 0x17) {
      uint8_t sum = 0;
      for (int i = 1; i <= 7; i++) {
        sum += buf[i];
      }
      uint8_t checksum = static_cast<uint8_t>((~sum) + 1);
      if (checksum == buf[8]) {
        uint16_t ppb = (static_cast<uint16_t>(buf[4]) << 8) | buf[5];
        latestPpm = ppb / 1000.0f;
      }
    }
  }

  return latestPpm;
}

// 读取 SenseAir S8 Modbus 寄存器 0x0003 (CO2 ppm)
int readS8CO2(uint8_t address) {
  uint8_t cmd[8] = { address, 0x04, 0x00, 0x03, 0x00, 0x01, 0, 0 };
  uint16_t crc = modbusCRC(cmd, 6);
  cmd[6] = crc & 0xFF;
  cmd[7] = (crc >> 8) & 0xFF;

  while (S8Serial.available()) {
    S8Serial.read();
  }

  S8Serial.write(cmd, 8);
  S8Serial.flush();

  unsigned long startMs = millis();
  while (S8Serial.available() < 7 && (millis() - startMs) < 100) {
    delay(5);
  }

  if (S8Serial.available() < 7) {
    return -1;
  }

  uint8_t resp[7];
  S8Serial.readBytes(resp, 7);

  if (resp[0] != address || resp[1] != 0x04 || resp[2] != 0x02) {
    return -2;
  }

  uint16_t crcCalc = modbusCRC(resp, 5);
  uint16_t crcRecv = static_cast<uint16_t>(resp[5]) | (static_cast<uint16_t>(resp[6]) << 8);
  if (crcCalc != crcRecv) {
    return -5;
  }

  return (static_cast<int>(resp[3]) << 8) | resp[4];
}

void sensorsReadSlow(SensorData& data) {
  float hcho = readZE08();
  if (hcho >= 0.0f) {
    data.hcho_ppm   = hcho;
    data.hcho_valid = true;
  }

  int co2 = readS8CO2(0xFE);
  if (co2 < 0) {
    co2 = readS8CO2(0x68);
  }
  if (co2 >= 0) {
    data.co2_ppm   = co2;
    data.co2_valid = true;
  }

  Serial.printf(
      "[Sensors] CO2=%d ppm | HCHO=%.3f ppm (%.3f mg/m3) | T=%.1f C | RH=%.1f%% | VOC=%ld (raw=%u) | NOx=%ld (raw=%u)\n",
      data.co2_ppm,
      data.hcho_ppm,
      data.hcho_valid ? hchoPpmToMgM3(data.hcho_ppm, data) : -1.0f,
      data.sht_valid ? data.temperature_c : -99.0f,
      data.sht_valid ? data.humidity_rh : -1.0f,
      static_cast<long>(data.voc_index),
      data.sraw_voc,
      static_cast<long>(data.nox_index),
      data.sraw_nox);
}
