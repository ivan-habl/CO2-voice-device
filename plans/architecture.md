# Архитектура информирования о CO2

Данный документ описывает новую логику информирования об уровне углекислого газа, базирующуюся на событийной модели (State Machine) с применением гистерезиса для защиты от ложных срабатываний на границах пороговых значений.

## 1. Конечный автомат (State Machine)

Система всегда находится в одном из трех логических состояний:

- **NORMAL** (Норма): Уровень CO2 ниже 800 ppm.
- **WARNING** (Внимание): Уровень CO2 превысил 800 ppm, но не достиг 1200 ppm.
- **ALARM** (Тревога): Уровень CO2 превысил 1200 ppm.

Озвучивание предупреждений происходит **исключительно в момент перехода** между этими состояниями (по восходящей границе). Это решает проблему "повторяющихся фраз" при долгом нахождении в "грязной" зоне.

### Диаграмма состояний

```mermaid
stateDiagram-v2
    direction TB
    state "Норма (NORMAL)" as Normal
    state "Внимание (WARNING)" as Warning
    state "Тревога (ALARM)" as Alarm

    Normal --> Warning : Уровень ≥ 800 ppm\n▶️ Играть "060_previshenye_800ppm.mp3"
    Warning --> Normal : Уровень ≤ 750 ppm\n(Без звука)

    Warning --> Alarm : Уровень ≥ 1200 ppm\n▶️ Играть "061_previshenye_1200ppm.mp3"
    Alarm --> Warning : Уровень ≤ 1100 ppm\n(Без звука)
```

**Гистерезис** в 50-100 ppm (750 ppm для выхода из WARNING и 1100 ppm для выхода из ALARM) гарантирует стабильность алгоритма, если датчик дает показания с небольшим шумом на границе порога.

## 2. Логика отслеживания успешного проветривания

Для реализации функции оповещения о проветривании вводится независимый логический блок с использованием таймера и специального флага `needsVentilationAlert`.

- **Флаг `needsVentilationAlert`:** Изначально (при старте устройства) равен `false`.
- Как только система переходит в состояние `WARNING` (превышен порог 800 ppm), флаг устанавливается в `true`. Это означает: "Помещение загрязнено, система ожидает успешного проветривания".
- Если `needsVentilationAlert == true` и текущий уровень опускается ниже 650 ppm, запускается таймер.
- Если CO2 остается ниже 680 ppm в течение 5 минут (300 000 мс) непрерывно:
    - ▶️ Звучит фраза "062_dlitsya_5_minut.mp3".
    - Флаг `needsVentilationAlert` переводится в `false` (сообщение больше не повторится, пока CO2 снова не превысит 800 ppm).
- Если до истечения 5 минут уровень CO2 поднимается выше 680 ppm, таймер сбрасывается, но флаг `needsVentilationAlert` остается взведенным (система продолжает ждать качественного проветривания).

### Блок-схема логики проветривания

```mermaid
flowchart TD
    Start[Новые данные CO2] --> Cond1{CO2 > 800?}
    Cond1 -- Да --> Action1[Установить needsVentilationAlert = true]
    Cond1 -- Нет --> Cond2{CO2 < 650 \nИ needsVentilationAlert == true?}

    Cond2 -- Да --> Cond3{Таймер \nзапущен?}
    Cond3 -- Нет --> Action2[Запустить таймер 5 минут]
    Cond3 -- Да --> Cond4{Прошло \n5 минут?}
    Cond4 -- Да --> Action3[▶️ Озвучить фразу \n '062_dlitsya_5_minut.mp3'\nneedsVentilationAlert = false]
    Cond4 -- Нет --> End[Продолжить работу]

    Cond2 -- Нет --> Cond5{CO2 > 680?}
    Cond5 -- Да --> Action4[Остановить таймер \n(если запущен)]
    Cond5 -- Нет --> End

    Action1 --> End
    Action2 --> End
    Action3 --> End
    Action4 --> End
```

## 3. Изменения в кодовых файлах

Для внедрения алгоритма потребуется внести следующие изменения в проект:

### 3.1 `src/audio_player.cpp` и `include/audio_player.h`

- Добавление новой функции `void playSpecificPhrase(const char* filepath);`.
    - Эта функция будет похожа на `playCO2Level()`, но вместо сборки длинной фразы из массива, она будет:
        1. Очищать `audioQueue`.
        2. Добавлять переданный файл (например, `060_previshenye_800ppm.mp3`).
        3. Устанавливать `isAudioPlaying = true` и `needNextFile = true`.

### 3.2 `src/main.cpp`

- Добавление глобальных переменных состояний:
    - `enum CO2State { STATE_NORMAL, STATE_WARNING, STATE_ALARM };`
    - `CO2State currentState = STATE_NORMAL;`
    - `bool needsVentilationAlert = false;`
    - `uint32_t timerBelow650Start = 0;`
    - `bool isTimerBelow650Running = false;`
- Константы пороговых значений: `THRESHOLD_WARNING_UP` (800), `THRESHOLD_WARNING_DOWN` (750), `THRESHOLD_ALARM_UP` (1200), `THRESHOLD_ALARM_DOWN` (1100), `THRESHOLD_GOOD` (650), `THRESHOLD_GOOD_HYST` (680).
- Замена или дополнение текущей логики информирования (`if (millis() - lastAnnouncementTime >= ANNOUNCEMENT_INTERVAL)`) новой логикой, основанной на конечных автоматах, реализованной внутри отдельной функции `processCO2Logic()`, которая будет вызываться 1 раз в секунду, когда считываются данные.
