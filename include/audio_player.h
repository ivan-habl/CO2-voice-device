#pragma once

#include "Audio.h"
#include <Arduino.h>
#include <vector>

extern Audio audio;

extern std::vector<String> audioQueue;
extern bool isAudioPlaying;
extern volatile bool needNextFile;

// Воспроизвести следующий файл из очереди
void playNextInQueue();

// Callback: окончание воспроизведения MP3
void audio_eof_mp3(const char *info);

// Сформировать очередь и начать озвучивание уровня CO2
void playCO2Level(uint16_t co2);

// Воспроизвести конкретную фразу (файл)
void playSpecificPhrase(const char *filename);
