#pragma once
#include <WiFi.h>
#include "event_bus.h"

#define MAX_DEVICES 10

struct ConnectedDevice {
  bool     active;
  uint32_t ipRaw;
  uint8_t  mac[6];
  uint32_t connectedAt;
};

extern ConnectedDevice deviceList[MAX_DEVICES];
extern int deviceCount;

void wifiManagerInit();