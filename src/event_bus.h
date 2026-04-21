#pragma once
#include <Arduino.h>
#include <freertos/queue.h>

enum EventType {
  EVT_DEVICE_CONNECTED,
  EVT_DEVICE_DISCONNECTED,
  EVT_PLAY_AUDIO,
  EVT_VOICE_COMMAND,
  EVT_UPDATE_DISPLAY
};

struct SystemEvent {
  EventType type;
  uint8_t   mac[6];
  uint32_t  ipRaw;
  char      filename[32];
  int       commandId;
};

extern QueueHandle_t eventQueue;
extern QueueHandle_t audioQueue;