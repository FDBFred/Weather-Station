#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "src/Recording/record.h"
#include <pinout.h>
#include "src/Recording/SensorManager.h"
#include "src/Logging/DataManager.h"
//define WSD as the name of all the data (temp, windspeed etc) refer to esp32 sever file called DataServer
void setup() {
  Serial.begin(115200);
  //TODO: Initialize SD card and check for errors
  //TODO: Initialize sensors and check for errors
  //TODO: Initialize WiFi and check for errors
  //TODO: INitialise RTC and check for errors

  pinMode(BUILTIN_LED, OUTPUT);

  if (!DataManager::initializeQueue()) {
    Serial.println("Failed to initialize SensorQueue");
    return;
  }

  if (xTaskCreate(SensorManager::readSensorTask, "readSensors", 4096, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Failed to create sensor task");
    return;
  }

  if (xTaskCreate(DataManager::uploadDataTask, "uploadData", 4096, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Failed to create upload task");
    return;
  }
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(100)); 
}
