#pragma once
#include <string>


namespace DataManager
{

    enum class SensorType
    {
        TEMPERATURE,
        HUMIDITY,
        PRESSURE
    };

    struct DataRow
    {
        time_t timestamp;
        float dataValue;
        SensorType sensorType;
    };
    
    void uploadData(const DataRow& dataRow);
}