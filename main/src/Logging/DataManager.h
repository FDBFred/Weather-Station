#pragma once
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <vector>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace DataManager
{

    extern QueueHandle_t SensorQueue;

    enum class SensorType
    {
        TEMPERATURE,
        HUMIDITY,
        LIGHT,
        PRESSURE
    };

    struct DataRow
    {
        time_t timestamp;
        float dataValue;
        SensorType sensorType;
    };


    // Creates the queue and the SD card lock. Call before using anything below.
    bool initialize();
    void uploadDataTask(void *pvParameters);
    void uploadData(const DataRow& dataRow);

    // Daily log access for readers such as the web server. Safe to call while logging runs.
    // Log names look like "2026-11-30.csv". Any other name is rejected.

    // Fills names with every daily log, newest first. Returns false if the card cannot be read.
    bool listLogs(std::vector<String> &names);
    // Gets the current size of a log. Returns false if it cannot be opened.
    bool getLogSize(const char *name, size_t &size);
    // Copies up to length bytes, starting at offset, into buffer.
    // Returns the number of bytes copied, or 0 on failure or end of file.
    size_t readLog(const char *name, size_t offset, uint8_t *buffer, size_t length);
}