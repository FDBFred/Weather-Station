#include <SPI.h>
#include <WiFi.h>
#include <FS.h>
#include <SD.h>

char ssid[] = "networkSSID";          //  your network SSID (name)
char pass[] = "networkPassword";   // your network password

WiFiServer server(80);

void manageWebServer() {

    WiFiClient client = server.available();

    if (client) {

        if (client.connected()) {

            Serial.println("Connected to client");

            File WSD = SD.open("/weather.csv", FILE_READ);

            if (WSD) {

                uint8_t buffer[512];

                while (WSD.available()) {
                    size_t len = WSD.read(buffer, sizeof(buffer));
                    client.write(buffer, len);
                }

                WSD.close();

                Serial.println("Data sent");

            } else {
                Serial.println("Could not open weather.csv");
            }

            client.stop();
        }
    }
}

void webServerTask(void *) {
  bool serverStarted = false;
  uint32_t lastAttempt = millis();
  WiFi.begin(ssid, pass);

  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!serverStarted) {
        server.begin();
        serverStarted = true;
        Serial.print("Web server at ");
        Serial.println(WiFi.localIP());
      }
      manageWebServer();
    } else if (millis() - lastAttempt >= 10000) {
      lastAttempt = millis();
      Serial.println("WiFi not connected, retrying...");
      WiFi.disconnect();
      WiFi.begin(ssid, pass);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
 
