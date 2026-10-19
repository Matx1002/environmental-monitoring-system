#include <Wire.h>
#include <SPI.h>
#include <cinttypes>
#include <cmath>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <Adafruit_SGP41.h>
#include <VOCGasIndexAlgorithm.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

constexpr uint8_t kI2cSdaPin = 21;
constexpr uint8_t kI2cSclPin = 22;

constexpr uint32_t kI2cFrequencyHz = 100000;

constexpr uint32_t kSerialBaudRate = 115200;
constexpr uint32_t kSensorReadIntervalMs = 1000;
constexpr uint32_t kSensorTaskStackSize = 4096;
constexpr UBaseType_t kSensorTaskPriority = 1;
constexpr uint32_t kSgp41ConditioningDurationSeconds = 10;

constexpr uint8_t kBme280Address = 0x76;
constexpr uint8_t kBme280AlternateAddress = 0x77;
constexpr uint8_t kSgp41Address = 0x59;

constexpr char kMainLogTag[] = "MAIN";
constexpr char kSgp41LogTag[] = "SGP41";

Adafruit_BME280 bme;

Adafruit_SGP41 sgp;

VOCGasIndexAlgorithm vocAlgorithm;

bool bmeAvailable = false;
bool sgpAvailable = false;
uint8_t bmeAddress = kBme280Address;

void printValues(bool conditioning = false);

void sgp41Conditioning();

void sensorReadTask(void*);

bool i2cDeviceResponds(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

void setup() {

    Serial.begin(kSerialBaudRate);
    Wire.begin(kI2cSdaPin, kI2cSclPin, kI2cFrequencyHz);
    Wire.setTimeOut(50);

    Serial.println("I2C sensor scan");
    const bool bmeAt76 = i2cDeviceResponds(kBme280Address);
    const bool bmeAt77 = i2cDeviceResponds(kBme280AlternateAddress);
    const bool sgpAt59 = i2cDeviceResponds(kSgp41Address);
    Serial.printf("BME280 at 0x76: %s\n", bmeAt76 ? "found" : "not found");
    Serial.printf("BME280 at 0x77: %s\n", bmeAt77 ? "found" : "not found");
    Serial.printf("SGP40/SGP41 at 0x59: %s\n", sgpAt59 ? "found" : "not found");

    bmeAvailable = bme.begin(bmeAddress, &Wire);
    if (!bmeAvailable) {
        bmeAddress = kBme280AlternateAddress;
        bmeAvailable = bme.begin(bmeAddress, &Wire);
    }
    if (!bmeAvailable) {
        ESP_LOGE(kMainLogTag, "Could not find a valid BME280 sensor");
    }

    sgpAvailable = sgp.begin(kSgp41Address, &Wire);
    if (!sgpAvailable) {
        ESP_LOGE(kMainLogTag, "Could not find a valid SGP41 sensor");
    } else {
        sgp41Conditioning();
    }

    const BaseType_t taskCreationResult = xTaskCreate(
        sensorReadTask,
        "sensor-read",
        kSensorTaskStackSize,
        nullptr,
        kSensorTaskPriority,
        nullptr
    );

    if (taskCreationResult != pdPASS) {
        ESP_LOGE(kMainLogTag, "Could not create sensor read task");
        while (1) {
            delay(1000);
        }
    }

    ESP_LOGI(kMainLogTag, "Sensor read task started");

}

void loop() {
    delay(1000);
}

void sensorReadTask(void*) {
    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true) {
        printValues();
        vTaskDelayUntil(
            &lastWakeTime,
            pdMS_TO_TICKS(kSensorReadIntervalMs)
        );
    }
}

void sgp41Conditioning() {
    ESP_LOGI(kSgp41LogTag, "Conditioning (%" PRIu32 " seconds)...",
             kSgp41ConditioningDurationSeconds);
    for (uint32_t i = 0; i < kSgp41ConditioningDurationSeconds && sgpAvailable; ++i) {
        printValues(true);
        delay(kSensorReadIntervalMs);
    }
}

void printValues(bool conditioning) {
    float temperature = NAN;
    float humidity = NAN;
    float pressure = NAN;

    if (bmeAvailable && !i2cDeviceResponds(bmeAddress)) {
        bmeAvailable = false;
        ESP_LOGE(kMainLogTag, "BME280 disconnected; restart required");
    }
    if (bmeAvailable) {
        temperature = bme.readTemperature();
        humidity = bme.readHumidity();
        pressure = bme.readPressure() / 100.0F;
    }

    const bool temperatureValid = std::isfinite(temperature) &&
                                  temperature >= -40.0F && temperature <= 85.0F;
    const bool humidityValid = std::isfinite(humidity) &&
                               humidity >= 0.0F && humidity <= 100.0F;
    const bool pressureValid = std::isfinite(pressure) &&
                               pressure >= 300.0F && pressure <= 1100.0F;
    const bool compensationValid = temperatureValid && humidityValid;
    const float compensationTemperature = compensationValid ? temperature : 25.0F;
    const float compensationHumidity = compensationValid ? humidity : 50.0F;

    uint16_t sraw_voc = 0;
    uint16_t sraw_nox = 0;
    int32_t vocIndex = 0;
    bool vocValid = false;
    if (sgpAvailable) {
        vocValid = conditioning
            ? sgp.executeConditioning(&sraw_voc, compensationHumidity, compensationTemperature)
            : sgp.measureRawSignals(&sraw_voc, &sraw_nox, compensationHumidity, compensationTemperature);
        if (vocValid) {
            vocIndex = vocAlgorithm.process(sraw_voc);
        } else {
            sgpAvailable = false;
            ESP_LOGE(kSgp41LogTag, "Error reading SGP41 sensor; restart required");
        }
    }

    char temperatureText[24] = "N/A";
    char humidityText[24] = "N/A";
    char pressureText[24] = "N/A";
    char rawVocText[16] = "N/A";
    char vocIndexText[16] = "N/A";
    if (temperatureValid) snprintf(temperatureText, sizeof(temperatureText), "%.2f C", temperature);
    if (humidityValid) snprintf(humidityText, sizeof(humidityText), "%.2f %%", humidity);
    if (pressureValid) snprintf(pressureText, sizeof(pressureText), "%.2f hPa", pressure);
    if (vocValid) {
        snprintf(rawVocText, sizeof(rawVocText), "%u", sraw_voc);
        snprintf(vocIndexText, sizeof(vocIndexText), "%" PRId32, vocIndex);
    }
    ESP_LOGI(kSgp41LogTag,
             "Temperature: %s, pressure: %s, humidity: %s, raw VOC: %s, VOC index: %s%s%s",
             temperatureText, pressureText, humidityText, rawVocText, vocIndexText,
             vocValid && (conditioning || vocIndex == 0) ? " (VOC: warming up)" : "",
             vocValid && !compensationValid ? " (compensation: 25 C, 50 % RH)" : "");
}
