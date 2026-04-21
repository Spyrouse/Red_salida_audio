#include "voice_engine.h"
#include <Arduino.h>

void voiceEngineInit() {
  Serial.println("[VOICE] Motor de voz deshabilitado temporalmente");
}

void voiceEngineTask(void* pvParameters) {
  Serial.println("[VOICE] Tarea de voz no iniciada");
  vTaskDelete(nullptr);
}