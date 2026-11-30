#include <WiFi.h>
#include <vector>
#include "../Logging/DataManager.h"

char ssid[] = "networkSSID";          //  your network SSID (name)
char pass[] = "networkPassword";   // your network password

WiFiServer server(80);

namespace {

    const uint32_t REQUEST_TIMEOUT_MS = 3000;
    const size_t MAX_REQUEST_BYTES = 4096;

    // Reads the whole request, keeping only its first line
    // (for example "GET /2026-11-30.csv HTTP/1.1").
    // Returns false if the request is too long or does not arrive in time.
    bool readRequest(WiFiClient &client, char *requestLine, size_t size) {
        uint32_t start = millis();
        size_t total = 0;
        size_t stored = 0;
        size_t lineLength = 0;
        bool firstLine = true;

        while (millis() - start < REQUEST_TIMEOUT_MS && total < MAX_REQUEST_BYTES) {
            if (!client.available()) {
                if (!client.connected()) {
                    return false;
                }
                vTaskDelay(1);
                continue;
            }

            char c = static_cast<char>(client.read());
            ++total;

            if (c == '\r') {
                continue;
            }

            if (c == '\n') {
                if (lineLength == 0) {          // a blank line ends the headers
                    requestLine[stored] = '\0';
                    return true;
                }
                firstLine = false;
                lineLength = 0;
                continue;
            }

            ++lineLength;
            if (firstLine) {
                if (stored + 1 >= size) {
                    return false;
                }
                requestLine[stored++] = c;
            }
        }

        return false;
    }

    void sendError(WiFiClient &client, const char *status) {
        client.print("HTTP/1.1 ");
        client.print(status);
        client.print("\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n");
        client.print(status);
    }

    // The home page: a link for each daily log.
    void sendIndex(WiFiClient &client) {
        std::vector<String> names;

        if (!DataManager::listLogs(names)) {
            sendError(client, "503 Service Unavailable");
            return;
        }

        client.print("HTTP/1.1 200 OK\r\n"
                     "Content-Type: text/html; charset=utf-8\r\n"
                     "Cache-Control: no-store\r\n"
                     "Connection: close\r\n\r\n");
        client.print("<!DOCTYPE html><html><head>"
                     "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
                     "<title>Weather Station</title></head><body><h1>Daily logs</h1>");

        if (names.empty()) {
            client.print("<p>No logs yet.</p>");
        } else {
            client.print("<ul>");
            for (const String &name : names) {
                client.print("<li><a href=\"/");
                client.print(name.c_str());
                client.print("\">");
                client.print(name.c_str());
                client.print("</a></li>");
            }
            client.print("</ul>");
        }

        client.print("</body></html>");
    }

    void sendLog(WiFiClient &client, const char *name) {
        // Rows logged after this point are left for the next download.
        size_t fileSize = 0;

        if (!DataManager::getLogSize(name, fileSize)) {
            sendError(client, "404 Not Found");
            return;
        }

        // getLogSize only accepts YYYY-MM-DD.csv, so name is safe to put in a header.
        char headers[200];
        snprintf(headers, sizeof(headers),
                 "HTTP/1.1 200 OK\r\n"
                 "Content-Type: text/csv\r\n"
                 "Content-Disposition: attachment; filename=\"%s\"\r\n"
                 "Content-Length: %lu\r\n"
                 "Connection: close\r\n\r\n",
                 name, static_cast<unsigned long>(fileSize));
        client.print(headers);

        uint8_t buffer[1024];
        size_t offset = 0;

        while (offset < fileSize) {
            size_t remaining = fileSize - offset;
            size_t wanted = remaining < sizeof(buffer) ? remaining : sizeof(buffer);

            // The SD card is only locked during this call, not while sending.
            size_t len = DataManager::readLog(name, offset, buffer, wanted);

            if (len == 0 || client.write(buffer, len) != len) {
                break;
            }

            offset += len;
            vTaskDelay(1);   // give the logging task a turn between chunks
        }

        Serial.println(offset == fileSize ? "Data sent" : "Data transfer incomplete");
    }

    void handleRequest(WiFiClient &client) {
        char requestLine[128];

        if (!readRequest(client, requestLine, sizeof(requestLine))) {
            sendError(client, "400 Bad Request");
            return;
        }

        if (strncmp(requestLine, "GET ", 4) != 0) {
            sendError(client, "405 Method Not Allowed");
            return;
        }

        // Cut the line after the path, dropping " HTTP/1.1".
        char *path = requestLine + 4;
        char *end = strchr(path, ' ');
        if (end != nullptr) {
            *end = '\0';
        }

        if (strcmp(path, "/") == 0) {
            sendIndex(client);
        } else if (path[0] == '/') {
            sendLog(client, path + 1);
        } else {
            sendError(client, "400 Bad Request");
        }
    }

}

void manageWebServer() {

    WiFiClient client = server.available();

    if (client) {

        if (client.connected()) {

            Serial.println("Connected to client");

            handleRequest(client);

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
