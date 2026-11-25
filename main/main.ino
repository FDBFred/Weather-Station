#include <Ticker.h>
#include <record.h>

Ticker tempTicker, lightTicker, humidityTicker, pressureTicker;
volatile bool doTemp = false, doLight = false, doHumidity = false, doPressure = false;

void setup() {
  Serial.begin(115200);

  //still to set times in seconds

  tempTicker.attach(10, []{ doTemp = true; });   
  lightTicker.attach(60, []{ doLight = true; });
  humidityTicker.attach(120, []{ doHumidity = true; }); 
  pressureTicker.attach(180, []{ doPressure = true; });

}

void loop() {
  if (doTemp)  { doTemp = false;  readTemperature(); }
  if (doLight) { doLight = false; readLight(); }
  if (doHumidity) { doHumidity = false; readHumidity(); }
  if (doPressure) { doPressure = false; readPressure(); }
}



