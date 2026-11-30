# Reddam House Weather Station

[![Compile ESP32 sketch](https://github.com/FDBFred/Weather-Station/actions/workflows/esp32-build.yml/badge.svg)](https://github.com/FDBFred/Weather-Station/actions/workflows/esp32-build.yml)

Firmware for the Reddam House weather station, built on an ESP32. It records temperature, humidity, light and pressure, saves the readings to an SD card as one CSV file per day, and serves those files over Wi-Fi to any browser on the same network.

> [!IMPORTANT]
> The station is still in development. **All sensor readings are currently simulated** (random numbers), and there is no clock yet, so every reading is dated `1970-01-01`. Do not treat the data as real weather measurements.

## Contents

- [Project status](#project-status)
- [How it works](#how-it-works)
- [Hardware](#hardware)
- [Getting started](#getting-started)
- [Downloading data](#downloading-data)
- [Data format](#data-format)
- [Troubleshooting](#troubleshooting)
- [Development](#development)

## Project status

| Feature | Status |
| --- | --- |
| Scheduled readings running as FreeRTOS tasks | Working |
| Daily CSV logs on the SD card | Working |
| Wi-Fi connection with automatic retry | Working |
| Web page for listing and downloading logs | Working |
| Automated build and code checks on GitHub | Working |
| Real sensor drivers | To do (simulated data for now) |
| Real date and time (real-time clock) | To do |
| Start-up checks for the SD card, sensors, Wi-Fi and clock | To do |

## How it works

The firmware runs three tasks side by side:

```mermaid
flowchart LR
    S["Sensor task<br/>(SensorManager)"] -->|readings| Q["Queue<br/>(up to 15 readings)"]
    Q --> L["Logging task<br/>(DataManager)"]
    L -->|appends rows| C[("SD card<br/>/logs/YYYY-MM-DD.csv")]
    C -->|read in 1 KB chunks| W["Web server task<br/>(DataServer)"]
    W -->|"HTTP, port 80"| B["Browser"]
```

1. The **sensor task** takes each reading on its own schedule and puts it in a queue.
2. The **logging task** takes readings off the queue and appends them to that day's CSV file.
3. The **web server task** connects to Wi-Fi and lets people download the files.

The logging and web server tasks share the SD card. A lock inside `DataManager` ensures only one of them uses it at a time. Downloads are read in small chunks, so logging carries on while a file is being sent.

### Readings

| Reading | Taken every | Reserved GPIO pin | Simulated range |
| --- | --- | --- | --- |
| Temperature | 10 seconds | 32 | 0 to 60 |
| Light | 1 minute | 34 | 0 to 100 |
| Humidity | 2 minutes | 4 (`PIN_DHT`) | 0 to 100 |
| Pressure | 3 minutes | 35 | 900 to 1900 hPa |

The first reading of each type arrives one interval after start-up. The sensor pins are defined in [`main/pinout.h`](main/pinout.h) but are not read yet.

## Hardware

To run the current firmware you need:

- An ESP32 development board (the project is built for the **ESP32 Dev Module**)
- An SPI SD or microSD card module
- An SD card formatted as FAT32
- A USB data cable
- A 2.4 GHz Wi-Fi network with a name and password

Sensors are not needed while the readings are simulated.

### SD card wiring

| SD module pin | ESP32 pin |
| --- | --- |
| CS | GPIO 5 |
| SCK | GPIO 18 |
| MOSI | GPIO 23 |
| MISO | GPIO 19 |
| GND | GND |
| VCC | 3.3 V or 5 V, depending on your module |

The on-board LED on **GPIO 2** flashes for half a second after each temperature reading.

## Getting started

### 1. Get the code

```bash
git clone https://github.com/FDBFred/Weather-Station.git
cd Weather-Station
```

### 2. Set your Wi-Fi details

Edit these two lines near the top of [`main/src/WebServer/DataServer.cpp`](main/src/WebServer/DataServer.cpp):

```cpp
char ssid[] = "networkSSID";          // replace with your network name
char pass[] = "networkPassword";      // replace with your network password
```

Changing [`main/constants.h`](main/constants.h) has no effect, because the web server does not use it yet.

Networks that require a username as well as a password (WPA2-Enterprise), or a sign-in web page, are not supported.

> [!WARNING]
> This repository is public. Never commit a real network name or password.

### 3. Build and upload

Use either the Arduino IDE or the Arduino CLI.

<details open>
<summary><strong>Arduino IDE</strong></summary>

1. In **Preferences**, add this to *Additional boards manager URLs*:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. In **Boards Manager**, install the latest **esp32** package by Espressif Systems.
3. Open `main/main.ino`.
4. Select the **ESP32 Dev Module** board and your serial port.
5. Click **Upload**.
6. Open the **Serial Monitor** at **115200 baud**.

</details>

<details>
<summary><strong>Arduino CLI</strong></summary>

Install the ESP32 core (first time only). Skip `config init` if you already have a configuration file.

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
```

Compile, upload and watch the output, replacing `COM3` with your port (`arduino-cli board list` shows it):

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 main
arduino-cli upload -p COM3 --fqbn esp32:esp32:esp32 main
arduino-cli monitor -p COM3 --config baudrate=115200
```

</details>

### 4. Check that it is running

The serial output should show the station's address, followed by readings as they are saved:

```text
Web server at 192.168.1.50
Data uploaded: 1970-01-01 00:00:00,temperature,23.00
```

## Downloading data

On a device connected to the same network, open the address shown in the serial output, for example `http://192.168.1.50/`. The page lists the daily logs, newest first. Click one to download it.

| Request | Result |
| --- | --- |
| `GET /` | Web page listing the daily logs |
| `GET /YYYY-MM-DD.csv` | Downloads the log for that date |

From a terminal:

```bash
curl -O http://192.168.1.50/1970-01-01.csv
```

A download contains the rows saved up to the moment it started.

| Error | Meaning |
| --- | --- |
| `400 Bad Request` | The request was malformed, too long or too slow |
| `404 Not Found` | There is no log with that name |
| `405 Method Not Allowed` | Only `GET` requests are accepted |
| `503 Service Unavailable` | The list of logs could not be read from the SD card |

The web server uses plain HTTP with no password, so anyone on the network can download the logs. It handles one visitor at a time.

## Data format

Logs are stored in the `/logs` folder on the SD card, in files named `YYYY-MM-DD.csv`. Each line holds one reading, and there is **no header row**:

```csv
1970-01-01 00:00:00,temperature,23.00
1970-01-01 00:00:00,light,81.00
1970-01-01 00:00:00,humidity,47.00
```

| Column | Description |
| --- | --- |
| Timestamp | `YYYY-MM-DD HH:MM:SS` in UTC |
| Sensor | `temperature`, `humidity`, `light` or `pressure` |
| Value | The reading, to two decimal places |

Until the clock is implemented, every reading goes into `1970-01-01.csv`, and the file keeps growing across restarts.

## Troubleshooting

| What you see | What to check |
| --- | --- |
| `SD card initialization failed` | Check the wiring, make sure the card is inserted and formatted as FAT32, then restart the board |
| `Could not create the log folder` or `Could not open /logs/...` | Check that the card is seated, writable and not full |
| `WiFi not connected, retrying...` repeats | Check the name and password in `DataServer.cpp`, and that the network is 2.4 GHz |
| The address appears but the page does not load | Check that both devices are on the same network. Some networks block devices from reaching each other |
| `Failed to send data to queue` | Logging is falling behind. Check the SD card |
| All readings are dated `1970-01-01` | Expected for now (see [Project status](#project-status)) |

## Development

### Project layout

```text
main/
├── main.ino                  Start-up: sets up storage and creates the tasks
├── pinout.h                  GPIO pin assignments
├── constants.h               Wi-Fi placeholders (not used yet)
└── src/
    ├── Recording/
    │   ├── SensorManager.*   Reading schedule
    │   └── record.*          Sensor reads and LED flash
    ├── Logging/
    │   ├── DataManager.*     Queue, CSV logging and SD card access
    │   └── Timer.*           Current time (placeholder)
    └── WebServer/
        └── DataServer.*      Wi-Fi connection and web server
.github/
├── CODEOWNERS                Who reviews changes
└── workflows/esp32-build.yml Automated checks
```

### Adding a real sensor

1. Fill in the empty function for that sensor in `record.cpp` (for example `readLight()`). Read from the pin in `pinout.h`, then pass the value to `sendDataToQueue()` with the matching `SensorType`.
2. In `SensorManager.cpp`, change the call from `readLight(true)` to `readLight(false)`.

The LED flash is part of the simulated temperature code, so move it into `readTemperature()` if you want to keep it.

For a new kind of reading, also add it to the `SensorType` enum in `DataManager.h`, give it a name in `DataManager::uploadData()`, and schedule it in `SensorManager.cpp`.

Access the SD card from running tasks only through `DataManager`, so that the lock is always respected.

### Automated checks

Every push and pull request runs [these checks](.github/workflows/esp32-build.yml):

1. **File check.** Only `readme.md`, `.gitignore`, files in `.github/`, and `.ino`, `.h` and `.cpp` files in `main/` are allowed. To add anything else, such as images or a licence, update the pattern in the workflow too.
2. **Static analysis** with cppcheck.
3. **Compile** for `esp32:esp32:esp32`.

To run the last two locally:

```bash
cppcheck --enable=warning,performance,portability --error-exitcode=1 --language=c++ --std=c++17 --suppress=missingInclude --suppress=missingIncludeSystem main main/main.ino
arduino-cli compile --fqbn esp32:esp32:esp32 main
```

### Contributing

Work on a branch, open a pull request against `master`, and make sure the checks pass before merging.
