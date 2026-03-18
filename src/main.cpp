#include <Arduino.h>
#include <LittleFS.h>

#include "audio_player.h"
#include "display.h"
#include "sensor.h"

// --- Настройки порогов и гистерезиса ---
const uint16_t THRESHOLD_WARNING_UP = 800;
const uint16_t THRESHOLD_WARNING_DOWN = 750;

const uint16_t THRESHOLD_ALARM_UP = 1200;
const uint16_t THRESHOLD_ALARM_DOWN = 1100;

const uint16_t THRESHOLD_GOOD = 650;
const uint16_t THRESHOLD_GOOD_HYST = 680;

// --- Переменные состояния ---
enum CO2State { STATE_NORMAL,
                STATE_WARNING,
                STATE_ALARM };
CO2State currentState = STATE_NORMAL;

bool needsVentilationAlert = false;
uint32_t timerBelow650Start = 0;
bool isTimerBelow650Running = false;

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
    vTaskDelay(1); // <-- Добавить для стабильности аудио и предотвращения WDT

    // Проверка датчика - только когда не воспроизводим
    static uint32_t lastSensorCheck = 0;
    static uint32_t lastDisplayUpdate = 0;
    bool needDisplayUpdate = false;

    if (!isAudioPlaying && millis() - lastSensorCheck > 1000) {
        lastSensorCheck = millis();
        if (readSensorData()) {
            needDisplayUpdate = true;

            // --- ЛОГИКА КОНЕЧНОГО АВТОМАТА CO2 ---

            // 1. Проверка на превышения (Движение вверх)
            if (current_co2 >= THRESHOLD_ALARM_UP && currentState != STATE_ALARM) {
                currentState = STATE_ALARM;
                playSpecificPhrase("/061_previshenye_1200ppm.mp3");
                needsVentilationAlert = true;
            } else if (current_co2 >= THRESHOLD_WARNING_UP && current_co2 < THRESHOLD_ALARM_UP && currentState == STATE_NORMAL) {
                currentState = STATE_WARNING;
                playSpecificPhrase("/060_previshenye_800ppm.mp3");
                needsVentilationAlert = true;
            }

            // 2. Проверка на снижение (Гистерезис возврата)
            if (currentState == STATE_ALARM && current_co2 <= THRESHOLD_ALARM_DOWN) {
                currentState = STATE_WARNING;
            } else if (currentState == STATE_WARNING && current_co2 <= THRESHOLD_WARNING_DOWN) {
                currentState = STATE_NORMAL;
            }

            // 3. Таймер успешного проветривания
            if (current_co2 < THRESHOLD_GOOD) {
                if (needsVentilationAlert) {
                    if (!isTimerBelow650Running) {
                        isTimerBelow650Running = true;
                        timerBelow650Start = millis();
                    } else if (millis() - timerBelow650Start >= 5 * 60 * 1000) {
                        playSpecificPhrase("/062_dlitsya_5_minut.mp3");
                        needsVentilationAlert = false;
                        isTimerBelow650Running = false;
                    }
                }
            } else if (current_co2 > THRESHOLD_GOOD_HYST) {
                isTimerBelow650Running = false;
            }
        }
    }

    if (millis() - lastDisplayUpdate >= 1000) {
        lastDisplayUpdate = millis();
        needDisplayUpdate = true;
    }

    if (needDisplayUpdate) {
        // Так как таймера автоматического информирования больше нет,
        // передаем 0 в качестве оставшегося времени (или можно убрать параметр из функции в будущем)
        drawInterface(current_co2, current_temp, current_hum);
    }

    // Обработка кнопки - запускает озвучивание текущего уровня вручную
    static uint32_t lastButtonPress = 0;
    if (digitalRead(BUTTON_PIN) == LOW) {
        if (millis() - lastButtonPress > 300) {
            playCO2Level(current_co2);
            lastButtonPress = millis();
        }
    }
}
