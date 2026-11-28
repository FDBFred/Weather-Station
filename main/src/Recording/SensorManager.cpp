#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "SensorManager.h"
#include "record.h"

namespace SensorManager {

void readSensorTask(void *) {
  constexpr uint32_t tempInterval = 10'000;
  constexpr uint32_t lightInterval = 60'000;
  constexpr uint32_t humidityInterval = 120'000;
  constexpr uint32_t pressureInterval = 180'000;

  uint32_t now = millis();
  uint32_t lastTemp = now;
  uint32_t lastLight = now;
  uint32_t lastHumidity = now;
  uint32_t lastPressure = now;

  for (;;) {
    now = millis();

    if (now - lastTemp >= tempInterval) {
      lastTemp = now;
      readTemperature(true);
    }

    if (now - lastLight >= lightInterval) {
      lastLight = now;
      readLight(true);
    }

    if (now - lastHumidity >= humidityInterval) {
      lastHumidity = now;
      readHumidity(true);
    }

    if (now - lastPressure >= pressureInterval) {
      lastPressure = now;
      readPressure(true);
    }

    updateLed();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

}