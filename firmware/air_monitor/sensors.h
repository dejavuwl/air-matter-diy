#pragma once

#include <Arduino.h>

struct SensorData {
  int   co2_ppm    = -1;
  float hcho_ppm   = -1.0f;
  bool  co2_valid  = false;
  bool  hcho_valid = false;
};

void  sensorsInit();
void  sensorsRead(SensorData& data);
float readZE08();
int   readS8CO2(uint8_t address);
