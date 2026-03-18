#include "audio_player.h"

#include <LittleFS.h>

// --- Глобальные объекты аудио ---
Audio audio;

std::vector<String> audioQueue;
bool isAudioPlaying = false;
volatile bool needNextFile = false;

// --- Словари MP3-файлов для произношения чисел ---
static const char *const file_ones[] = {"", "/004_odin.mp3", "/005_dva.mp3", "/006_tri.mp3", "/007_chetyre.mp3", "/008_pyat.mp3", "/009_shest.mp3", "/010_sem.mp3", "/011_vosem.mp3", "/012_devyat.mp3"};
static const char *const file_teens[] = {"/013_desyat.mp3", "/014_odinnadtsat.mp3", "/015_dvenadtsat.mp3", "/016_trinadtsat.mp3", "/017_chetyrnadtsat.mp3", "/018_pyatnadtsat.mp3", "/019_shestnadtsat.mp3", "/020_semnadtsat.mp3", "/021_vosemnadtsat.mp3", "/022_devyatnadtsat.mp3"};
static const char *const file_tens[] = {"", "", "/023_dvadtsat.mp3", "/024_tridtsat.mp3", "/025_sorok.mp3", "/026_pyatdesyat.mp3", "/027_shestdesyat.mp3", "/028_semdesyat.mp3", "/029_vosemdesyat.mp3", "/030_devyanosto.mp3"};
static const char *const file_hundreds[] = {"", "/031_sto.mp3", "/032_dvesti.mp3", "/033_trista.mp3", "/034_chetyresta.mp3", "/035_pyatsot.mp3", "/036_shestsot.mp3", "/037_semsot.mp3", "/038_vosemsot.mp3", "/039_devyatsot.mp3"};
static const char *const file_thousands[] = {"", "/040_odna_tysyacha.mp3", "/041_dve_tysyachi.mp3", "/042_tri_tysyachi.mp3"};

void playNextInQueue() {
    while (!audioQueue.empty()) {
        String nextFile = audioQueue.front();
        audioQueue.erase(audioQueue.begin());
        if (audio.connecttoFS(LittleFS, nextFile.c_str())) {
            return;
        }
    }
    isAudioPlaying = false;
}

void audio_eof_mp3(const char * /*info*/) {
    needNextFile = true;
}

void playCO2Level(uint16_t co2) {
    if (isAudioPlaying || co2 == 0)
        return;

    audioQueue.clear();
    audioQueue.push_back("/000_chime.mp3");
    audioQueue.push_back("/001_level_co2.mp3");
    audioQueue.push_back("/002_sostavlyaet.mp3");

    int val = co2;
    int thousands = val / 1000;
    if (thousands >= 1 && thousands <= 3) {
        audioQueue.push_back(file_thousands[thousands]);
    }
    val %= 1000;

    int hundreds = val / 100;
    if (hundreds >= 1 && hundreds <= 9) {
        audioQueue.push_back(file_hundreds[hundreds]);
    }
    val %= 100;

    if (val >= 10 && val <= 19) {
        audioQueue.push_back(file_teens[val - 10]);
    } else {
        int tens = val / 10;
        if (tens >= 2 && tens <= 9) {
            audioQueue.push_back(file_tens[tens]);
        }
        int ones = val % 10;
        if (ones >= 1 && ones <= 9) {
            audioQueue.push_back(file_ones[ones]);
        }
    }

    audioQueue.push_back("/003_ppm.mp3");

    if (co2 <= 800) {
        audioQueue.push_back("/050_v_predelakh.mp3");
    } else if (co2 <= 1200) {
        audioQueue.push_back("/051_dopustimyy.mp3");
    } else {
        audioQueue.push_back("/052_vysokiy.mp3");
    }

    isAudioPlaying = true;
    needNextFile = true;
}

void playSpecificPhrase(const char *filename) {
    if (isAudioPlaying)
        return;

    audioQueue.clear();
    audioQueue.push_back(filename);
    isAudioPlaying = true;
    needNextFile = true;
}
