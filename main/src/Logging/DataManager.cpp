#include "DataManager.h"
#include <SPI.h>
#include <SD.h>
#include "pinout.h"

void DataManager::uploadData(const DataRow &dataRow)
{
    if (!SD.begin(PIN_SD_CS)) {
        Serial.println("SD card initialization failed");
    }

    File file = SD.open("/weather.csv", FILE_APPEND);
    
    if (!file) {
        Serial.println("Could not open weather.csv");
        return;
    }

    const char *sensorName;

    switch (dataRow.sensor) {
        case DataManager::SensorType::Temperature: sensorName = "temperature"; break;
        case DataManager::SensorType::Humidity:    sensorName = "humidity";    break;
        case DataManager::SensorType::Light:       sensorName = "light";       break;
        case DataManager::SensorType::Pressure:    sensorName = "pressure";    break;
    }

    file.printf("%lld,%s,%.2f\n",
            static_cast<long long>(dataRow.timestamp),
            sensorName,
            dataRow.dataValue);
    file.close();
}