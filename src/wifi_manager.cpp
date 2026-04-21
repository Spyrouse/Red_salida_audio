#include "wifi_manager.h"
#include <esp_wifi.h>
#include <esp_netif.h>

ConnectedDevice deviceList[MAX_DEVICES];
int deviceCount = 0;

static const char*    AP_SSID     = "ESP32-Hub";
static const char*    AP_PASSWORD = "12345678";
static const IPAddress AP_IP(192, 168, 4, 1);
static const IPAddress AP_GW(192, 168, 4, 1);
static const IPAddress AP_SUBNET(255, 255, 255, 0);

static void wifiEventHandler(WiFiEvent_t event, WiFiEventInfo_t info) {
  SystemEvent evt;
  memset(&evt, 0, sizeof(evt));

  if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) {
    for (int i = 0; i < MAX_DEVICES; i++) {
      if (!deviceList[i].active) {
        deviceList[i].active      = true;
        deviceList[i].ipRaw       = 0;
        deviceList[i].connectedAt = millis();
        memcpy(deviceList[i].mac, info.wifi_ap_staconnected.mac, 6);
        deviceCount++;

        evt.type = EVT_DEVICE_CONNECTED;
        memcpy(evt.mac, info.wifi_ap_staconnected.mac, 6);
        xQueueSendFromISR(eventQueue, &evt, nullptr);
        break;
      }
    }

  } else if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) {
    for (int i = 0; i < MAX_DEVICES; i++) {
      if (deviceList[i].active &&
          memcmp(deviceList[i].mac,
                 info.wifi_ap_stadisconnected.mac, 6) == 0) {
        deviceList[i].active = false;
        deviceList[i].ipRaw  = 0;
        deviceCount--;

        evt.type = EVT_DEVICE_DISCONNECTED;
        memcpy(evt.mac, info.wifi_ap_stadisconnected.mac, 6);
        xQueueSendFromISR(eventQueue, &evt, nullptr);

        // Audio de desconexión
        memset(&evt, 0, sizeof(evt));
        evt.type = EVT_PLAY_AUDIO;
        strncpy(evt.filename, "/desvinculado.wav", 32);
        xQueueSendFromISR(audioQueue, &evt, nullptr);
        break;
      }
    }

  } else if (event == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) {
    // Buscar el dispositivo sin IP asignada aún y asignarle la IP
    uint32_t assignedIp = info.wifi_ap_staipassigned.ip.addr;

    // Buscar el último conectado sin IP (FIFO)
    for (int i = 0; i < MAX_DEVICES; i++) {
      if (deviceList[i].active && deviceList[i].ipRaw == 0) {
        deviceList[i].ipRaw = assignedIp;

        evt.type = EVT_PLAY_AUDIO;
        strncpy(evt.filename, "/conectado.wav", 32);
        xQueueSendFromISR(audioQueue, &evt, nullptr);

        memset(&evt, 0, sizeof(evt));
        evt.type = EVT_UPDATE_DISPLAY;
        xQueueSendFromISR(eventQueue, &evt, nullptr);
        break;
      }
    }
  }
}

void wifiManagerInit() {
  memset(deviceList, 0, sizeof(deviceList));
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_GW, AP_SUBNET);
  WiFi.softAP(AP_SSID, AP_PASSWORD, 1, 0, MAX_DEVICES);
  WiFi.onEvent(wifiEventHandler);
  Serial.printf("AP iniciado: %s\n", AP_SSID);
  Serial.printf("IP AP: %s\n", AP_IP.toString().c_str());
}