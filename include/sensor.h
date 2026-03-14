#pragma once

#include <SensirionI2CScd4x.h>
#include <Wire.h>

#include "config.h"

extern SensirionI2cScd4x scd4x;

extern uint16_t current_co2;
extern float current_temp;
extern float current_hum;

// Инициализация I2C и датчика SCD41 (вызвать в setup())
void sensorBegin();

// Опрос датчика; обновляет current_co2/temp/hum при наличии новых данных.
// Возвращает true, если данные обновились.
bool readSensorData();
