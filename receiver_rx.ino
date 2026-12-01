// ============================================================
// LIVESTOCK HEALTH MONITOR
// ESP32 RECEIVER + LCD + LORA + THINGSPEAK + BUZZER
//
// LoRa packet:
// COW_001,temperature,bpm
//
// LCD:
// TEMP: XX.X C
// BPM:  XX.X
//
// BUZZER:
// GPIO 27
// Temperature alarm only
// ============================================================

#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ============================================================
// WIFI
// ============================================================

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ============================================================
// THINGSPEAK
// ============================================================

const char* THINGSPEAK_API_KEY =
  "YOUR_THINGSPEAK_WRITE_API_KEY";

const unsigned long THINGSPEAK_INTERVAL = 15000;

unsigned long lastThingSpeakUpload = 0;

// ============================================================
// LORA
// ============================================================

#define LORA_SS   5
#define LORA_RST  14
#define LORA_DIO0 26

#define LORA_FREQUENCY 433E6

// ============================================================
// LCD
// ============================================================

#define LCD_SDA 21
#define LCD_SCL 22

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ============================================================
// BUZZER
// ============================================================

#define BUZZER_PIN 27

// Temperature alarm threshold
#define TEMP_LOW_ALERT 25.0
#define TEMP_HIGH_ALERT 35.0

// ============================================================
// SENSOR VALUES
// ============================================================

float temperature = 0.0;
float bpm = 0.0;

bool haveData = false;


// ============================================================
// LCD
// ============================================================

void showLCD() {

  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print("TEMP: ");
  lcd.print(temperature, 1);
  lcd.print((char)223);
  lcd.print("C");

  lcd.setCursor(0, 1);

  lcd.print("BPM:  ");
  lcd.print(bpm, 1);
}


// ============================================================
// BUZZER CONTROL
// ============================================================

void checkTemperatureAlarm() {

  if (temperature < TEMP_LOW_ALERT ||
      temperature > TEMP_HIGH_ALERT) {

    digitalWrite(BUZZER_PIN, HIGH);

    Serial.println("TEMPERATURE ALERT");
    Serial.println("BUZZER ON");

  } else {

    digitalWrite(BUZZER_PIN, LOW);

    Serial.println("Temperature in demo range");
    Serial.println("BUZZER OFF");
  }
}


// ============================================================
// WIFI
// ============================================================

void connectWiFi() {

  Serial.println();

  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED &&
         attempts < 30) {

    delay(500);

    Serial.print(".");

    attempts++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("WiFi connected!");

    Serial.print("IP address: ");

    Serial.println(
      WiFi.localIP()
    );

  } else {

    Serial.println("WiFi connection failed.");

    Serial.println(
      "LoRa and LCD will continue working."
    );
  }
}


// ============================================================
// THINGSPEAK
// ============================================================

void sendToThingSpeak() {

  if (!haveData) {
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println(
      "WiFi not connected - cloud upload skipped."
    );

    return;
  }

  HTTPClient http;

  String url =
    "https://api.thingspeak.com/update";

  url += "?api_key=";
  url += THINGSPEAK_API_KEY;

  url += "&field1=";
  url += String(temperature, 1);

  url += "&field2=";
  url += String(bpm, 1);

  Serial.println();
  Serial.println("Uploading to ThingSpeak...");

  http.begin(url);

  int responseCode =
    http.GET();

  Serial.print(
    "ThingSpeak response: "
  );

  Serial.println(responseCode);

  if (responseCode == 200) {

    String response =
      http.getString();

    Serial.print(
      "ThingSpeak entry: "
    );

    Serial.println(response);

    if (response != "0") {

      Serial.println(
        "Cloud upload SUCCESS"
      );

    } else {

      Serial.println(
        "Cloud upload rejected"
      );
    }

  } else {

    Serial.println(
      "ThingSpeak upload failed"
    );
  }

  http.end();
}


// ============================================================
// RECEIVE LORA
// ============================================================

void receiveLoRa() {

  int packetSize =
    LoRa.parsePacket();

  if (!packetSize) {
    return;
  }

  String received = "";

  while (LoRa.available()) {

    received +=
      (char)LoRa.read();
  }

  Serial.println();
  Serial.println(
    "=============================="
  );

  Serial.print(
    "Received: "
  );

  Serial.println(received);

  Serial.print(
    "RSSI: "
  );

  Serial.println(
    LoRa.packetRssi()
  );


  // ----------------------------------------------------------
  // Expected:
  //
  // COW_001,30.2,64.2
  // ----------------------------------------------------------

  int firstComma =
    received.indexOf(',');

  int secondComma =
    received.indexOf(
      ',',
      firstComma + 1
    );

  if (firstComma == -1 ||
      secondComma == -1) {

    Serial.println(
      "Invalid packet format"
    );

    return;
  }


  // Temperature

  String tempString =
    received.substring(
      firstComma + 1,
      secondComma
    );


  // BPM

  String bpmString =
    received.substring(
      secondComma + 1
    );


  temperature =
    tempString.toFloat();

  bpm =
    bpmString.toFloat();

  haveData = true;


  // ----------------------------------------------------------
  // Serial output
  // ----------------------------------------------------------

  Serial.print(
    "Temperature: "
  );

  Serial.print(
    temperature,
    1
  );

  Serial.println(" C");


  Serial.print(
    "Heart Rate: "
  );

  Serial.print(
    bpm,
    1
  );

  Serial.println(
    " BPM"
  );


  // ----------------------------------------------------------
  // LCD
  // ----------------------------------------------------------

  showLCD();

  Serial.println(
    "LCD updated"
  );


  // ----------------------------------------------------------
  // TEMPERATURE ALARM
  // ----------------------------------------------------------

  checkTemperatureAlarm();


  Serial.println(
    "=============================="
  );
}


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(1000);


  // ----------------------------------------------------------
  // BUZZER
  // ----------------------------------------------------------

  pinMode(
    BUZZER_PIN,
    OUTPUT
  );

  digitalWrite(
    BUZZER_PIN,
    LOW
  );


  // ----------------------------------------------------------
  // LCD
  // ----------------------------------------------------------

  Wire.begin(
    LCD_SDA,
    LCD_SCL
  );

  lcd.init();

  lcd.backlight();

  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print(
    "Livestock Health"
  );

  lcd.setCursor(0, 1);

  lcd.print(
    "Starting..."
  );


  // ----------------------------------------------------------
  // LORA
  // ----------------------------------------------------------

  LoRa.setPins(
    LORA_SS,
    LORA_RST,
    LORA_DIO0
  );

  Serial.println();

  Serial.println(
    "Starting LoRa..."
  );


  if (!LoRa.begin(
        LORA_FREQUENCY
      )) {

    Serial.println(
      "LoRa FAILED"
    );

    lcd.clear();

    lcd.setCursor(0, 0);

    lcd.print(
      "LoRa ERROR"
    );

    while (true) {

      delay(1000);
    }
  }


  Serial.println(
    "LoRa READY"
  );


  // ----------------------------------------------------------
  // WIFI
  // ----------------------------------------------------------

  connectWiFi();


  // ----------------------------------------------------------
  // READY
  // ----------------------------------------------------------

  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print(
    "Waiting for data"
  );

  lcd.setCursor(0, 1);

  lcd.print(
    "LoRa READY"
  );


  Serial.println();

  Serial.println(
    "SYSTEM READY"
  );
}


// ============================================================
// LOOP
// ============================================================

void loop() {

  // Receive LoRa continuously

  receiveLoRa();


  // ThingSpeak every 15 seconds

  if (haveData &&
      millis() -
      lastThingSpeakUpload >=
      THINGSPEAK_INTERVAL) {

    lastThingSpeakUpload =
      millis();

    sendToThingSpeak();
  }


  // Reconnect WiFi if necessary

  if (WiFi.status() != WL_CONNECTED) {

    static unsigned long
      lastWiFiAttempt = 0;

    if (millis() -
        lastWiFiAttempt >=
        10000) {

      lastWiFiAttempt =
        millis();

      connectWiFi();
    }
  }
}
