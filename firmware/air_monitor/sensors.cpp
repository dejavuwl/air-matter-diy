#include "sensors.h"

#include <HardwareSerial.h>
#include "config.h"

namespace {
HardwareSerial HCHOSerial(2);
HardwareSerial S8Serial(1);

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
}  // namespace

void sensorsInit() {
  HCHOSerial.begin(9600, SERIAL_8N1, PIN_ZE08_RX, PIN_ZE08_TX);
  S8Serial.begin(9600, SERIAL_8N1, PIN_S8_RX, PIN_S8_TX);
  Serial.println("[Sensors] ZE08 & SenseAir S8 UART initialized");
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

  // 最长等待 100ms 直到收到 7 字节响应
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

void sensorsRead(SensorData& data) {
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

  Serial.printf("[Sensors] CO2: %d ppm | HCHO: %.3f ppm (%.3f mg/m3)\n",
                data.co2_ppm,
                data.hcho_ppm,
                data.hcho_valid ? (data.hcho_ppm * HCHO_PPM_TO_MGM3) : -1.0f);
}
