#pragma once

#include <Arduino.h>

struct SensorData {
  // SenseAir S8
  int   co2_ppm              = -1;
  bool  co2_valid            = false;

  // ZE08-CH2O
  float hcho_ppm             = -1.0f;
  bool  hcho_valid           = false;

  // SHT41
  float temperature_c        = NAN;
  float humidity_rh          = NAN;
  bool  sht_present          = false;
  bool  sht_valid            = false;

  // SGP41 + Sensirion Gas Index Algorithm
  uint16_t sraw_voc          = 0;
  uint16_t sraw_nox          = 0;
  int32_t  voc_index         = 0;
  int32_t  nox_index         = 0;
  bool     sgp41_present     = false;
  bool     sraw_voc_valid    = false;
  bool     sraw_nox_valid    = false;
  bool     voc_index_valid   = false;
  bool     nox_index_valid   = false;
  uint16_t sgp41_cond_remain = 0;  // 剩余 NOx 预热秒数（10 -> 0）
};

void  sensorsInit(SensorData& data);
void  sensorsTick1Hz(SensorData& data);   // 必须严格每秒调用 1 次（驱动 SHT41 + SGP41）
void  sensorsReadSlow(SensorData& data);  // 每 3~5 秒调用（读取 ZE08 + SenseAir S8）
float hchoPpmToMgM3(float ppm, const SensorData& data);
float readZE08();
int   readS8CO2(uint8_t address);
