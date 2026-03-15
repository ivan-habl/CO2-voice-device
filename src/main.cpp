#include <Arduino.h>
#include <LittleFS.h>

#include "audio_player.h"
#include "display.h"
#include "sensor.h"

const uint32_t ANNOUNCEMENT_INTERVAL = 30 * 60 * 1000; // 45 minutes
uint32_t lastAnnouncementTime = 0;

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
    sensorBegin();

    lastAnnouncementTime = millis();
}

void loop() {
    if (needNextFile) {
        needNextFile = false;
        playNextInQueue();
    }

    audio.loop();
    vTaskDelay(1); // <-- Добавить для стабильности аудио и предотвращения WDT

    // Проверка датчика - только когда не воспроизводим
    static uint32_t lastSensorCheck = 0;
    static uint32_t lastDisplayUpdate = 0;
    bool needDisplayUpdate = false;

    if (!isAudioPlaying && millis() - lastSensorCheck > 1000) {
        lastSensorCheck = millis();
        if (readSensorData()) {
            needDisplayUpdate = true;
        }
    }

    if (millis() - lastDisplayUpdate >= 1000) {
        lastDisplayUpdate = millis();
        needDisplayUpdate = true;
    }

    if (needDisplayUpdate) {
        uint32_t elapsed = millis() - lastAnnouncementTime;
        uint32_t remaining_sec = (elapsed >= ANNOUNCEMENT_INTERVAL) ? 0 : (ANNOUNCEMENT_INTERVAL - elapsed) / 1000;
        drawInterface(current_co2, current_temp, current_hum, remaining_sec);
    }

    if (millis() - lastAnnouncementTime >= ANNOUNCEMENT_INTERVAL) {
        if (current_co2 > 0) {
            playCO2Level(current_co2);
        }
        lastAnnouncementTime = millis();
    }

    // Обработка кнопки
    static uint32_t lastButtonPress = 0;
    if (digitalRead(BUTTON_PIN) == LOW) {
        if (millis() - lastButtonPress > 300) {
            playCO2Level(current_co2);
            lastButtonPress = millis();
            lastAnnouncementTime = millis(); // Сброс таймера при ручном запуске
        }
    }
}
