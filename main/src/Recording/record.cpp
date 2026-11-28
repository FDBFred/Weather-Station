#include "../../pinout.h"
#include <Arduino.h>
#include "record.h"
#include "../Logging/Timer.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <cstdlib>

static bool ledPulseActive = false;
static unsigned long ledPulseStartedAt = 0;


void readTemperature()
{
  //todo

}

void readTemperature(bool simulatedData)
{
    if (simulatedData) {
      
      int randomNum = rand() % 61;

      sendDataToQueue(randomNum, DataManager::SensorType::TEMPERATURE);

      digitalWrite(BUILTIN_LED, HIGH);
      ledPulseStartedAt = millis();
      ledPulseActive = true;
    } else {
        readTemperature();
    }
}

void updateLed()
{
    if (ledPulseActive && millis() - ledPulseStartedAt >= 500) {
        digitalWrite(BUILTIN_LED, LOW);
        ledPulseActive = false;
    }
}

void sendDataToQueue(float dataValue, DataManager::SensorType sensorType)
{
    DataManager::DataRow dataRow;
    dataRow.timestamp = getCurrentTime();
    dataRow.dataValue = dataValue;
    dataRow.sensorType = sensorType;

    if (xQueueSend(DataManager::SensorQueue, &dataRow, pdMS_TO_TICKS(100)) != pdPASS) {
        Serial.println("Failed to send data to queue");
    } 
}

void readLight()
{
  //todo
}

void readLight(bool simulatedData)
{
  if (simulatedData) {
    int randomNum = rand() % 101;

    sendDataToQueue(randomNum, DataManager::SensorType::LIGHT);
  } else {
    readLight();
  }
}



void readHumidity()
{
  //todo
}

void readHumidity(bool simulatedData)
{
    if (simulatedData) {
      int randomNum = rand() % 101;

      sendDataToQueue(randomNum, DataManager::SensorType::HUMIDITY);

    } else {
        readHumidity();
    }
}


void readPressure()
{
  //todo
}

void readPressure(bool simulatedData)
{
  if (simulatedData) {
    int randomNum = rand() % 1001 + 900; // Simulated pressure between 900 and 2000 hPa

    sendDataToQueue(randomNum, DataManager::SensorType::PRESSURE);

  } else {
    readPressure();
  }
}
