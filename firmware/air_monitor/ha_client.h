#pragma once

#include <Arduino.h>
#include "sensors.h"

void networkInit();
bool networkIsConnected();
int  networkUpload(const SensorData& data);
