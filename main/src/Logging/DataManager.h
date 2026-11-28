#pragma once
#include <time.h>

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


    bool initializeQueue();
    void uploadDataTask(void *pvParameters);
    void uploadData(const DataRow& dataRow);
}