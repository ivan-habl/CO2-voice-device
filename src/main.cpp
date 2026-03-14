#include <Arduino.h>
#include <LittleFS.h>

#include "audio_player.h"
#include "display.h"
#include "sensor.h"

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
        if (readSensorData()) {
            drawInterface(current_co2, current_temp, current_hum);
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
