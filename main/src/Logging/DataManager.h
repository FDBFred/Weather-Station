#pragma once
#include <string>


namespace DataManager
{
    struct DataRow
    {
        time_t timestamp;
        float dataValue;
        std::string sensor;
    };
    
    void uploadData();
}