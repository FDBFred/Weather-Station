#include <SPI.h>
#include <WiFi.h>
#include <FS.h>
#include <SD.h>

char ssid[] = "myNetwork";          //  your network SSID (name)
char pass[] = "myPassword";   // your network password
int status = WL_IDLE_STATUS;

WiFiServer server(80);

void setup() {
  // initialize serial:
  Serial.begin(9600);
  if (!SD.begin()) {
    Serial.println("SD card mount failed");
    while(true);
  }
  Serial.println("Attempting to connect to WPA network...");
  Serial.print("SSID: ");
  Serial.println(ssid);

  status = WiFi.begin(ssid, pass);
  if ( status != WL_CONNECTED) {
    Serial.println("Couldn't get a wifi connection");
    while(true);
  }
  else {
    server.begin();
    Serial.print("Connected to wifi. My address:");
    IPAddress myAddress = WiFi.localIP();
    Serial.println(myAddress);

  }
}


void loop() {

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
 
