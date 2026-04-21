// audio_engine.cpp
#include "audio_engine.h"
#include "event_bus.h"
#include <driver/i2s.h>
#include <SPIFFS.h>

#define I2S_DAC_PORT    I2S_NUM_0
#define AUDIO_BUF_SIZE  1024

static void i2sDacInit() {
  i2s_config_t cfg = {
    .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate          = 16000,   // ajustar si los WAV son 22050
    .bits_per_sample      = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format       = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count        = 8,
    .dma_buf_len          = 64,
    .use_apll             = true,
    .tx_desc_auto_clear   = true,
  };
  i2s_pin_config_t pins = {
    .bck_io_num   = I2S_DAC_BCLK,
    .ws_io_num    = I2S_DAC_LRC,
    .data_out_num = I2S_DAC_DIN,
    .data_in_num  = I2S_PIN_NO_CHANGE,
  };
  i2s_driver_install(I2S_DAC_PORT, &cfg, 0, nullptr);
  i2s_set_pin(I2S_DAC_PORT, &pins);
}

// Reproduce un archivo WAV desde SPIFFS
// Parsea el encabezado de 44 bytes y envía los datos PCM al I2S
void audioPlay(const char* path) {
  File f = SPIFFS.open(path, "r");
  if (!f) {
    Serial.printf("Audio no encontrado: %s\n", path);
    return;
  }

  // Saltar encabezado WAV (44 bytes estándar)
  // Para mayor robustez se puede parsear el campo "data" chunk
  uint8_t header[44];
  f.read(header, 44);

  // Extraer sample rate del encabezado y reconfigurar I2S si es diferente
  uint32_t sampleRate = *(uint32_t*)(header + 24);
  uint16_t bitsPerSample = *(uint16_t*)(header + 34);
  if (sampleRate != 16000) {
    i2s_set_clk(I2S_DAC_PORT, sampleRate,
                (i2s_bits_per_sample_t)bitsPerSample, I2S_CHANNEL_MONO);
  }

  uint8_t buf[AUDIO_BUF_SIZE];
  size_t bytesWritten;
  while (f.available()) {
    int bytesRead = f.read(buf, AUDIO_BUF_SIZE);
    i2s_write(I2S_DAC_PORT, buf, bytesRead, &bytesWritten, portMAX_DELAY);
  }
  f.close();

  // Silencio al finalizar (evita clic)
  uint8_t silence[256] = {0};
  i2s_write(I2S_DAC_PORT, silence, sizeof(silence), &bytesWritten, portMAX_DELAY);
}

void audioEngineInit() {
  i2sDacInit();
}

void audioEngineTask(void* pvParameters) {
  audioEngineInit();
  SystemEvent evt;
  for (;;) {
    // Espera eventos de audio bloqueando indefinidamente
    if (xQueueReceive(eventQueue, &evt, portMAX_DELAY) == pdTRUE) {
      if (evt.type == EVT_PLAY_AUDIO) {
        audioPlay(evt.filename);
      }
    }
  }
}
