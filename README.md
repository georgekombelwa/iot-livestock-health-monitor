# IoT Livestock Health Monitoring System (LoRa + ESP32 + ThingSpeak)

Final-year project, BEng Electrical and Electronics Engineering, University of Zambia (2026).

This system watches a cow's body temperature and heart rate from a distance. A sensor unit worn by the animal takes readings and sends them by long-range LoRa radio to a receiver (gateway). The gateway shows the readings on an LCD, sounds a buzzer if the temperature is outside a safe range, and uploads the data over Wi-Fi to the ThingSpeak cloud platform so the readings are stored and charted.

## How it works

```
[Animal unit - Arduino Nano]                     [Gateway - ESP32]
 DS18B20 temperature sensor  \                 /  16x2 I2C LCD (TEMP / BPM)
 Pulse sensor (A0)            > LoRa 433 MHz  <   Buzzer alarm (temperature)
 Heart-rate calculation      /   "COW_001,temp,bpm"  \  Wi-Fi -> ThingSpeak cloud
```

1. **Transmitter (`transmitter_tx/`)**: the Arduino Nano reads temperature from a DS18B20 sensor and a pulse signal from an analog sensor. It smooths the signal, tracks the baseline and uses a threshold to detect heartbeats, accepting only realistic beat intervals. Every 5 seconds it sends a packet like `COW_001,38.5,72.0` over LoRa.
2. **Receiver / gateway (`receiver_rx/`)**: the ESP32 receives each packet, checks and parses it, and shows temperature and BPM on the LCD. It turns the buzzer on when temperature is outside the alert range, and uploads readings to ThingSpeak every 15 seconds, reconnecting to Wi-Fi automatically if the connection drops.

During testing, the ThingSpeak channel logged more than 167 temperature and heart-rate readings.

## Hardware

| Transmitter | Receiver / gateway |
|---|---|
| Arduino Nano | ESP32 dev board |
| 433 MHz LoRa module (e.g. SX1278) | 433 MHz LoRa module (e.g. SX1278) |
| DS18B20 temperature probe | 16x2 LCD with I2C backpack (address 0x27) |
| Analog pulse / heart-rate sensor | Active buzzer |

Pin assignments are listed at the top of each `.ino` file.

## Software and libraries

Built with Arduino IDE. Install these through **Library Manager**:

- `LoRa` by Sandeep Mistry
- `OneWire` and `DallasTemperature` (transmitter)
- `LiquidCrystal_I2C` (receiver)
- `WiFi` and `HTTPClient` come with the ESP32 board package

## Setup

1. Open `receiver_rx/receiver_rx.ino` and fill in your own values:
   ```cpp
   const char* WIFI_SSID = "YOUR_WIFI_SSID";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
   const char* THINGSPEAK_API_KEY = "YOUR_THINGSPEAK_WRITE_API_KEY";
   ```
2. Upload `transmitter_tx.ino` to the Arduino Nano and `receiver_rx.ino` to the ESP32.
3. Open Serial Monitor at 115200 baud to watch packets arrive.

## Limitations and next steps

- The heart-rate reading is sensitive to sensor placement and movement, so the alarm uses temperature only.
- Planned improvements: support for several animals per gateway, a mobile/web dashboard, GPS location, solar/battery power, and trend analysis of the cloud data.

## Author

**George Kombelwa**, Lusaka, Zambia · georgekombelwa@gmail.com
