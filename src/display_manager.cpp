// display_manager.cpp
#include "display_manager.h"
#include "wifi_manager.h"
#include <Wire.h>

static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

// Parámetros de scroll
static const int LINE_HEIGHT  = 10;  // px por línea (fuente 1 = 8px + 2 margen)
static const int HEADER_H     = 12;  // espacio reservado para el título
static const int VISIBLE_ROWS = (OLED_HEIGHT - HEADER_H) / LINE_HEIGHT; // 5 filas
static int scrollOffset = 0;
static uint32_t lastScroll = 0;
static const uint32_t SCROLL_INTERVAL_MS = 1500;

void displayManagerInit() {
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    Serial.println("ERROR: OLED no encontrado");
    return;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.display();
}

static void renderDisplay() {
  display.clearDisplay();

  // Encabezado
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("AP-Hub ");
  display.print(deviceCount);
  display.print("/10");
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  // Scroll automático si hay más dispositivos de los visibles
  if (deviceCount > VISIBLE_ROWS && millis() - lastScroll > SCROLL_INTERVAL_MS) {
    scrollOffset = (scrollOffset + 1) % deviceCount;
    lastScroll = millis();
  }
  if (deviceCount <= VISIBLE_ROWS) scrollOffset = 0;

  // Listar dispositivos con offset
  int row = 0;
  int shown = 0;
  for (int i = 0; i < MAX_DEVICES && shown < VISIBLE_ROWS; i++) {
    if (!deviceList[i].active) continue;

    int logicalIdx = (scrollOffset + shown) % deviceCount;
    // Contar el logicalIdx-ésimo dispositivo activo
    int activeCount = 0;
    int targetSlot = -1;
    for (int j = 0; j < MAX_DEVICES; j++) {
      if (deviceList[j].active) {
        if (activeCount == logicalIdx) { targetSlot = j; break; }
        activeCount++;
      }
    }
    if (targetSlot < 0) { shown++; continue; }

    int y = HEADER_H + (shown * LINE_HEIGHT);
    display.setCursor(0, y);
    display.print(shown + 1 + scrollOffset);
    display.print(". ");
    // Convertir ipRaw a string legible
    IPAddress ip(deviceList[targetSlot].ipRaw);
    display.print(ip.toString());
    shown++;
  }

  if (deviceCount == 0) {
    display.setCursor(0, HEADER_H + 10);
    display.print("Esperando...");
  }

  display.display();
}

void displayManagerTask(void* pvParameters) {
  displayManagerInit();
  for (;;) {
    renderDisplay();
    vTaskDelay(pdMS_TO_TICKS(300));
  }
}
