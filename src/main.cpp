#include <Arduino.h>
#include <SPIFFS.h>
#include <esp_wifi.h>
#include "event_bus.h"
#include "wifi_manager.h"
#include "display_manager.h"
#include "audio_engine.h"
#include "voice_engine.h"

QueueHandle_t eventQueue;
QueueHandle_t audioQueue;

void eventDispatcherTask(void* pvParameters) {
  SystemEvent evt;
  for (;;) {
    if (xQueueReceive(eventQueue, &evt, portMAX_DELAY) != pdTRUE) continue;

    switch (evt.type) {

      case EVT_DEVICE_CONNECTED:
        Serial.printf("[EVT] Dispositivo conectado\n");
        break;

      case EVT_DEVICE_DISCONNECTED:
        Serial.printf("[EVT] Dispositivo desconectado\n");
        break;

      case EVT_UPDATE_DISPLAY:
        // Display se refresca por polling en su propia tarea
        break;

      case EVT_PLAY_AUDIO:
        xQueueSend(audioQueue, &evt, 0);
        break;

      case EVT_VOICE_COMMAND: {
        int targetDevice = evt.commandId - 1;
        int activeIdx    = 0;

        for (int i = 0; i < MAX_DEVICES; i++) {
          if (!deviceList[i].active) continue;

          if (activeIdx == targetDevice) {
            Serial.printf("[VOICE] Desvinculando dispositivo %d\n",
                          targetDevice + 1);

            // Marcar como inactivo
            deviceList[i].active = false;
            deviceList[i].ipRaw  = 0;
            deviceCount--;

            // Audio de confirmación
            SystemEvent audioEvt;
            memset(&audioEvt, 0, sizeof(audioEvt));
            audioEvt.type = EVT_PLAY_AUDIO;
            strncpy(audioEvt.filename, "/desconectado.wav", 32);
            xQueueSend(audioQueue, &audioEvt, 0);
            break;
          }
          activeIdx++;
        }
        break;
      }

      default:
        break;
    }
  }
}

void audioTask(void* pvParameters) {
  audioEngineInit();
  SystemEvent evt;
  for (;;) {
    if (xQueueReceive(audioQueue, &evt, portMAX_DELAY) == pdTRUE) {
      if (evt.type == EVT_PLAY_AUDIO) {
        audioPlay(evt.filename);
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  if (!SPIFFS.begin(true)) {
    Serial.println("ERROR: SPIFFS no montado");
    return;
  }
  Serial.println("SPIFFS OK");

  // Crear queues
  eventQueue = xQueueCreate(20, sizeof(SystemEvent));
  audioQueue = xQueueCreate(5,  sizeof(SystemEvent));

  // Inicializar WiFi AP
  wifiManagerInit();

  // Tareas en Core 0
  xTaskCreatePinnedToCore(displayManagerTask,  "Display",   4096,
                          nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(eventDispatcherTask, "EventBus",  4096,
                          nullptr, 3, nullptr, 0);

  // Tareas en Core 1
  xTaskCreatePinnedToCore(audioTask,       "Audio", 8192,
                          nullptr, 5, nullptr, 1);
  xTaskCreatePinnedToCore(voiceEngineTask, "Voice", 16384,
                          nullptr, 4, nullptr, 1);

  Serial.println("Sistema iniciado");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}