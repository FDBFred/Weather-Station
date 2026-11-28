#include "DataManager.h"
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "../../pinout.h"

QueueHandle_t DataManager::SensorQueue;

bool DataManager::initializeQueue()
{
    SensorQueue = xQueueCreate(15, sizeof(DataRow));
    if (SensorQueue == nullptr)
    {
        Serial.println("Failed to create SensorQueue");
        return false;
    }
    return true;
}



void DataManager::uploadDataTask(void *pvParameters)
{
    for (;;) {
        DataRow receivedData;

        if (xQueueReceive(SensorQueue, &receivedData, portMAX_DELAY) == pdPASS) {
            uploadData(receivedData);
        } else {
            Serial.println("Failed to receive data from queue");
        }   
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}




static bool formatTime(time_t timestamp, char *buffer, size_t bufferSize) {
    tm timeInfo{};
    if (gmtime_r(&timestamp, &timeInfo) == nullptr) {
        return false;
    }

    return strftime(buffer, bufferSize, "%Y-%m-%d %H:%M:%S", &timeInfo) > 0;
}


void DataManager::uploadData(const DataRow &dataRow)
{
    if (!SD.begin(PIN_SD_CS)) {
        Serial.println("SD card initialization failed");
        return;
    }

    File file = SD.open("/weather.csv", FILE_APPEND);
    
    if (!file) {
        Serial.println("Could not open weather.csv");
        return;
    }

    const char *sensorName;

    switch (dataRow.sensorType) {
        case DataManager::SensorType::TEMPERATURE: sensorName = "temperature"; break;
        case DataManager::SensorType::HUMIDITY:    sensorName = "humidity";    break;
        case DataManager::SensorType::LIGHT:       sensorName = "light";       break;
        case DataManager::SensorType::PRESSURE:    sensorName = "pressure";    break;
        default:
            Serial.println("Unknown sensor type");
            file.close();
            return;
    }

    char timestampText[20];
    if (!formatTime(dataRow.timestamp, timestampText, sizeof(timestampText))) {
        Serial.println("Could not format timestamp");
        file.close();

        return;
    }

    file.printf("%s,%s,%.2f\n", timestampText, sensorName, dataRow.dataValue);
    file.close();
    Serial.printf("Data uploaded: %s,%s,%.2f\n", timestampText, sensorName, dataRow.dataValue);
    
}
