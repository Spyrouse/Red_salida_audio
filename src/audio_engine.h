// audio_engine.h
#pragma once

// Pines I2S DAC (MAX98357A)
#define I2S_DAC_DIN   7
#define I2S_DAC_BCLK  15
#define I2S_DAC_LRC   16

void audioEngineInit();
void audioEngineTask(void* pvParameters);
void audioPlay(const char* path);  // llamar solo desde la tarea de audio
