#pragma once
#include "../Logging/DataManager.h"

void updateLed();
void sendDataToQueue(float dataValue,  DataManager::SensorType sensorType);

void readTemperature();
void readTemperature(bool simulatedData);

void readLight();
void readLight(bool simulatedData);

void readHumidity();
void readHumidity(bool simulatedData);

void readPressure();
void readPressure(bool simulatedData);

