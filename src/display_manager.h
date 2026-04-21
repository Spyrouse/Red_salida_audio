// display_manager.h
#pragma once
#include <Adafruit_SSD1306.h>

#define OLED_WIDTH  128
#define OLED_HEIGHT  64
#define OLED_I2C_ADDR 0x3C
#define OLED_SDA_PIN  41
#define OLED_SCL_PIN  42

void displayManagerInit();
void displayManagerTask(void* pvParameters);
