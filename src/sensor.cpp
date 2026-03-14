#include "sensor.h"

#include <Arduino.h>

// --- Глобальные объект и данные датчика ---
SensirionI2cScd4x scd4x;

uint16_t current_co2 = 0;
float current_temp = 0.0f;
float current_hum = 0.0f;

void sensorBegin() {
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

bool readSensorData() {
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
            return true;
        }
    }
    return false;
}
