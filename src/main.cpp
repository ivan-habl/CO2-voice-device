#include "Audio.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <SensirionI2CScd4x.h>
#include <Wire.h>
#include <vector>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// --- Настройка пинов ---
// LGFX (ST7735S)
#define LCD_SCK 12
#define LCD_MOSI 11
#define LCD_RES 10
#define LCD_DC 4
#define LCD_CS 5

// SCD41
#define I2C_SDA 8
#define I2C_SCL 9

// MAX98357A
#define I2S_LRC 1
#define I2S_BCLK 3
#define I2S_DIN 2

// Кнопка
#define BUTTON_PIN 7

// --- Глобальные объекты ---
SensirionI2cScd4x scd4x;
Audio audio;

uint16_t current_co2 = 0;
float current_temp = 0.0f;
float current_hum = 0.0f;

// --- Очередь аудиофайлов ---
std::vector<String> audioQueue;
bool isAudioPlaying = false;
volatile bool needNextFile = false;

// Словари для сборки чисел
const char *const file_ones[] = {"", "/004_odin.mp3", "/005_dva.mp3", "/006_tri.mp3", "/007_chetyre.mp3", "/008_pyat.mp3", "/009_shest.mp3", "/010_sem.mp3", "/011_vosem.mp3", "/012_devyat.mp3"};
const char *const file_teens[] = {"/013_desyat.mp3", "/014_odinnadtsat.mp3", "/015_dvenadtsat.mp3", "/016_trinadtsat.mp3", "/017_chetyrnadtsat.mp3", "/018_pyatnadtsat.mp3", "/019_shestnadtsat.mp3", "/020_semnadtsat.mp3", "/021_vosemnadtsat.mp3", "/022_devyatnadtsat.mp3"};
const char *const file_tens[] = {"", "", "/023_dvadtsat.mp3", "/024_tridtsat.mp3", "/025_sorok.mp3", "/026_pyatdesyat.mp3", "/027_shestdesyat.mp3", "/028_semdesyat.mp3", "/029_vosemdesyat.mp3", "/030_devyanosto.mp3"};
const char *const file_hundreds[] = {"", "/031_sto.mp3", "/032_dvesti.mp3", "/033_trista.mp3", "/034_chetyresta.mp3", "/035_pyatsot.mp3", "/036_shestsot.mp3", "/037_semsot.mp3", "/038_vosemsot.mp3", "/039_devyatsot.mp3"};
const char *const file_thousands[] = {"", "/040_odna_tysyacha.mp3", "/041_dve_tysyachi.mp3", "/042_tri_tysyachi.mp3"};

// --- Настройка экрана LGFX ---
class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_ST7735S _panel_instance;
    lgfx::Bus_SPI _bus_instance;

  public:
    LGFX(void) {
        {
            auto cfg = _bus_instance.config();
            cfg.spi_host = SPI2_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 27000000;
            cfg.freq_read = 16000000;
            cfg.spi_3wire = false;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = LCD_SCK;
            cfg.pin_mosi = LCD_MOSI;
            cfg.pin_miso = -1;
            cfg.pin_dc = LCD_DC;
            _bus_instance.config(cfg);
            _panel_instance.setBus(&_bus_instance);
        }
        {
            auto cfg = _panel_instance.config();
            cfg.pin_cs = LCD_CS;
            cfg.pin_rst = LCD_RES;
            cfg.pin_busy = -1;
            cfg.panel_width = 128;
            cfg.panel_height = 160;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable = true;
            cfg.invert = false;
            cfg.rgb_order = false;
            cfg.dlen_16bit = false;
            cfg.bus_shared = false;
            _panel_instance.config(cfg);
        }
        setPanel(&_panel_instance);
    }
};
LGFX lcd;
LGFX_Sprite sprite(&lcd);

// --- Функции аудио ---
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

void audio_eof_mp3(const char *info) {
    needNextFile = true;
}

void playCO2Level(uint16_t co2) {
    if (isAudioPlaying || co2 == 0)
        return;

    audioQueue.clear();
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

    isAudioPlaying = true;
    needNextFile = true;
}

// --- Интерфейс ---
void drawInterface(uint16_t co2, float temp, float hum) {
    sprite.fillScreen(TFT_BLACK);

    sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite.setTextDatum(top_center);

    sprite.setFont(&fonts::lgfxJapanGothic_16);
    sprite.drawString("CO2 Level", 64, 10);

    sprite.setFont(&fonts::FreeSansBold24pt7b);
    if (co2 == 0) {
        sprite.drawString("---", 64, 40);
    } else {
        if (co2 > 1500) {
            sprite.setTextColor(TFT_RED, TFT_BLACK);
        } else if (co2 > 1000) {
            sprite.setTextColor(TFT_YELLOW, TFT_BLACK);
        } else {
            sprite.setTextColor(TFT_GREEN, TFT_BLACK);
        }
        sprite.drawString(String(co2), 64, 40);
    }

    sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite.setFont(&fonts::lgfxJapanGothic_16);
    sprite.drawString("PPM", 64, 85);

    sprite.drawLine(10, 110, 118, 110, TFT_DARKGREY);

    sprite.setTextDatum(middle_left);
    sprite.setFont(&fonts::Font2);

    if (co2 == 0) {
        sprite.drawString("Temp: --.- C", 10, 125);
        sprite.drawString("Hum:  --.- %", 10, 145);
    } else {
        sprite.drawString("Temp: " + String(temp, 1) + " C", 10, 125);
        sprite.drawString("Hum:  " + String(hum, 1) + " %", 10, 145);
    }

    sprite.pushSprite(0, 0);
}

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000)
        ;

    Serial.println("\n\n--- SYSTEM START ---");

    pinMode(BUTTON_PIN, INPUT_PULLUP);

    // Инициализация экрана
    lcd.init();
    lcd.setRotation(0);
    sprite.createSprite(128, 160);
    drawInterface(0, 0, 0); // Экран загрузки

    // Инициализация LittleFS
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS Mount Failed!");
    }

    // Инициализация I2S (Аудио)
    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DIN);
    audio.setVolume(21);        // Громкость от 0 до 21
    audio.setOutput48KHz(true); // Фиксируем I2S на 48 кГц, исключаем reconfigI2S при смене файла

    Audio::audio_info_callback = [](Audio::msg_t msg) {
        if (msg.e == Audio::evt_eof) {
            audio_eof_mp3(msg.msg);
        }
    };

    // Инициализация I2C и датчика SCD41
    Wire.begin(I2C_SDA, I2C_SCL);
    scd4x.begin(Wire, 0x62);

    uint16_t error;
    char errorMessage[256];

    // Остановка предыдущих измерений
    error = scd4x.stopPeriodicMeasurement();
    if (error) {
        Serial.print("Error trying to execute stopPeriodicMeasurement(): ");
        errorToString(error, errorMessage, 256);
        Serial.println(errorMessage);
    }
    delay(500);

    // Запуск измерений
    error = scd4x.startPeriodicMeasurement();
    if (error) {
        Serial.print("Error trying to execute startPeriodicMeasurement(): ");
        errorToString(error, errorMessage, 256);
        Serial.println(errorMessage);
    }
}

void loop() {
    if (needNextFile) {
        needNextFile = false;
        playNextInQueue();
    }

    audio.loop();

    // Проверка датчика - только когда не воспроизводим
    static uint32_t lastSensorCheck = 0;
    if (!isAudioPlaying && millis() - lastSensorCheck > 1000) {
        lastSensorCheck = millis();
        bool isDataReady = false;
        uint16_t error = scd4x.getDataReadyStatus(isDataReady);

        if (!error && isDataReady) {
            uint16_t co2;
            float temperature, humidity;
            error = scd4x.readMeasurement(co2, temperature, humidity);

            if (!error && co2 > 0) {
                current_co2 = co2;
                current_temp = temperature;
                current_hum = humidity;
                drawInterface(current_co2, current_temp, current_hum);
            }
        }
    }

    // Обработка кнопки
    static uint32_t lastButtonPress = 0;
    if (digitalRead(BUTTON_PIN) == LOW) {
        if (millis() - lastButtonPress > 300) {
            playCO2Level(current_co2);
            lastButtonPress = millis();
        }
    }
}
