#include "DataManager.h"
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <freertos/semphr.h>
#include <algorithm>
#include <ctype.h>
#include "../../pinout.h"

QueueHandle_t DataManager::SensorQueue;

namespace {

    // One CSV file per day is stored in this folder.
    const char *const LOG_DIR = "/logs";

    // Every SD card access takes this lock, so only one task uses the card at a time.
    SemaphoreHandle_t sdMutex = nullptr;

    // Holds the lock until it goes out of scope, including on early returns.
    struct SdLock {
        SdLock() { xSemaphoreTake(sdMutex, portMAX_DELAY); }
        ~SdLock() { xSemaphoreGive(sdMutex); }
        SdLock(const SdLock &) = delete;
        SdLock &operator=(const SdLock &) = delete;
    };

    // True only for names shaped like YYYY-MM-DD.csv ('#' stands for a digit).
    bool isLogName(const char *name) {
        for (const char *pattern = "####-##-##.csv"; *pattern != '\0'; ++pattern, ++name) {
            bool matches = (*pattern == '#') ? isdigit(static_cast<unsigned char>(*name)) != 0
                                             : *name == *pattern;
            if (!matches) {
                return false;
            }
        }
        return *name == '\0';
    }

    // Builds the full path of a log. Rejecting other names keeps readers inside LOG_DIR.
    bool makeLogPath(const char *name, char *path, size_t pathSize) {
        if (!isLogName(name)) {
            return false;
        }
        snprintf(path, pathSize, "%s/%s", LOG_DIR, name);
        return true;
    }

}

bool DataManager::initialize()
{
    sdMutex = xSemaphoreCreateMutex();
    if (sdMutex == nullptr)
    {
        Serial.println("Failed to create SD card mutex");
        return false;
    }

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
    const char *sensorName;

    switch (dataRow.sensorType) {
        case DataManager::SensorType::TEMPERATURE: sensorName = "temperature"; break;
        case DataManager::SensorType::HUMIDITY:    sensorName = "humidity";    break;
        case DataManager::SensorType::LIGHT:       sensorName = "light";       break;
        case DataManager::SensorType::PRESSURE:    sensorName = "pressure";    break;
        default:
            Serial.println("Unknown sensor type");
            return;
    }

    char timestampText[20];
    if (!formatTime(dataRow.timestamp, timestampText, sizeof(timestampText))) {
        Serial.println("Could not format timestamp");
        return;
    }

    // The first 10 characters of the timestamp are the date, which names the file.
    char path[32];
    snprintf(path, sizeof(path), "%s/%.10s.csv", LOG_DIR, timestampText);

    SdLock lock;

    if (!SD.begin(PIN_SD_CS)) {
        Serial.println("SD card initialization failed");
        return;
    }

    if (!SD.exists(LOG_DIR) && !SD.mkdir(LOG_DIR)) {
        Serial.println("Could not create the log folder");
        return;
    }

    File file = SD.open(path, FILE_APPEND);

    if (!file) {
        Serial.printf("Could not open %s\n", path);
        return;
    }

    file.printf("%s,%s,%.2f\n", timestampText, sensorName, dataRow.dataValue);
    file.close();
    Serial.printf("Data uploaded: %s,%s,%.2f\n", timestampText, sensorName, dataRow.dataValue);

}


bool DataManager::listLogs(std::vector<String> &names)
{
    names.clear();

    {
        SdLock lock;

        if (!SD.begin(PIN_SD_CS)) {
            return false;
        }

        if (!SD.exists(LOG_DIR)) {
            return true;   // nothing has been logged yet
        }

        File folder = SD.open(LOG_DIR);
        if (!folder) {
            return false;
        }

        for (File entry = folder.openNextFile(); entry; entry = folder.openNextFile()) {
            if (!entry.isDirectory() && isLogName(entry.name())) {
                names.push_back(String(entry.name()));
            }
            entry.close();
        }

        folder.close();
    }

    // Sorting does not touch the card, so the lock is already released.
    std::sort(names.begin(), names.end(),
              [](const String &a, const String &b) { return b < a; });
    return true;
}


bool DataManager::getLogSize(const char *name, size_t &size)
{
    char path[32];
    if (!makeLogPath(name, path, sizeof(path))) {
        return false;
    }

    SdLock lock;

    File file = SD.open(path, FILE_READ);
    if (!file) {
        return false;
    }

    size = file.size();
    file.close();
    return true;
}


size_t DataManager::readLog(const char *name, size_t offset, uint8_t *buffer, size_t length)
{
    char path[32];
    if (!makeLogPath(name, path, sizeof(path))) {
        return 0;
    }

    SdLock lock;

    File file = SD.open(path, FILE_READ);
    if (!file) {
        return 0;
    }

    size_t bytesRead = 0;
    if (file.seek(offset)) {
        bytesRead = file.read(buffer, length);
    }

    file.close();
    return bytesRead;
}
