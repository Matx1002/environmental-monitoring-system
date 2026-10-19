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

void printValues();

void sgp41Conditioning();

void sensorReadTask(void*);

bool i2cDeviceResponds(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

void setup() {

    Serial.begin(kSerialBaudRate);
    Wire.begin(kI2cSdaPin, kI2cSclPin, kI2cFrequencyHz);

    Serial.println("I2C sensor scan");
    const bool bmeAt76 = i2cDeviceResponds(kBme280Address);
    const bool bmeAt77 = i2cDeviceResponds(kBme280AlternateAddress);
    const bool sgpAt59 = i2cDeviceResponds(kSgp41Address);
    Serial.printf("BME280 at 0x76: %s\n", bmeAt76 ? "found" : "not found");
    Serial.printf("BME280 at 0x77: %s\n", bmeAt77 ? "found" : "not found");
    Serial.printf("SGP40/SGP41 at 0x59: %s\n", sgpAt59 ? "found" : "not found");

    if (!bme.begin(kBme280Address, &Wire) &&
        !bme.begin(kBme280AlternateAddress, &Wire)) {
        ESP_LOGE(kMainLogTag, "Could not find a valid BME280 sensor");
        while (1);
    }

    if (!sgp.begin(kSgp41Address, &Wire)) {
        ESP_LOGE(kMainLogTag, "Could not find a valid SGP41 sensor");
        while (1);
    }

    sgp41Conditioning();

    ESP_LOGI(kMainLogTag, "BME280 and SGP41 sensors initialized successfully");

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
    float temperature = 0.0;
    float humidity = 0.0;
    float pressure = 0.0;

    uint16_t sraw_voc = 0;
    uint16_t sraw_nox = 0;
    int32_t vocIndex = 0;

    ESP_LOGI(kSgp41LogTag, "Conditioning (%" PRIu32 " seconds)...",
             kSgp41ConditioningDurationSeconds);

    for (uint32_t i = 0; i < kSgp41ConditioningDurationSeconds; ++i) {
        temperature = bme.readTemperature();
        humidity = bme.readHumidity();
        pressure = bme.readPressure() / 100.0F;

        if (!std::isfinite(temperature) || temperature < -45.0F ||
            temperature > 130.0F || !std::isfinite(humidity) ||
            humidity < 0.0F || humidity > 100.0F) {
            ESP_LOGE(kSgp41LogTag,
                     "Skipping conditioning: invalid BME280 data (%.2f C, %.2f %%)",
                     temperature, humidity);
            delay(1000);
            continue;
        }

        if (sgp.executeConditioning(&sraw_voc, humidity, temperature)) {
            vocIndex = vocAlgorithm.process(sraw_voc);

            ESP_LOGI(kSgp41LogTag,
                     "Temperature: %.2f C, pressure: %.2f hPa, humidity: %.2f %%, "
                     "raw VOC: %u, VOC index: %" PRId32 "%s",
                     temperature, pressure, humidity, sraw_voc,
                     vocIndex, vocIndex == 0 ? " (VOC: warming up)" : "");

        } else {
            ESP_LOGE(kSgp41LogTag, "Error conditioning SGP41 sensor");
        }
        delay(1000);
    }

}

void printValues() {

    float temperature = 0.0;
    float humidity = 0.0;
    float pressure = 0.0;

    uint16_t sraw_voc = 0;
    uint16_t sraw_nox = 0;
    int32_t vocIndex = 0;

    temperature = bme.readTemperature();
    humidity = bme.readHumidity();
    pressure = bme.readPressure() / 100.0F;

    if (!std::isfinite(temperature) || temperature < -45.0F ||
        temperature > 130.0F || !std::isfinite(humidity) ||
        humidity < 0.0F || humidity > 100.0F) {
        ESP_LOGE(kSgp41LogTag,
                 "VOC unavailable: invalid BME280 data (%.2f C, %.2f %%)",
                 temperature, humidity);
        return;
    }

    if (sgp.measureRawSignals(&sraw_voc, &sraw_nox, humidity, temperature)) {
        vocIndex = vocAlgorithm.process(sraw_voc);
    } else {
        ESP_LOGE(kSgp41LogTag, "VOC unavailable: error reading SGP41 sensor");
        ESP_LOGI(kSgp41LogTag,
                 "Temperature: %.2f C, pressure: %.2f hPa, humidity: %.2f %%",
                 temperature, pressure, humidity);
        return;
    }

    ESP_LOGI(kSgp41LogTag,
             "Temperature: %.2f C, pressure: %.2f hPa, humidity: %.2f %%, "
             "raw VOC: %u, VOC index: %" PRId32 "%s",
             temperature, pressure, humidity, sraw_voc,
             vocIndex, vocIndex == 0 ? " (VOC: warming up)" : "");
}
