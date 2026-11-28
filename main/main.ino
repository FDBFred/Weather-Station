#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "src/Recording/record.h"
#include <pinout.h>
#include "src/Recording/SensorManager.h"
//define WSD as the name of the api for all the data (temp, windspeed etc)
void setup() {
  Serial.begin(115200);

  pinMode(BUILTIN_LED, OUTPUT);

  if (xTaskCreate(SensorManager::readSensorTask, "readSensors", 4096, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Failed to create sensor task");
  }

  if (xTaskCreate())

}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(100)); 
}
