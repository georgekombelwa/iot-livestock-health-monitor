#include <SPI.h>
#include <LoRa.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// =========================
// PINS
// =========================

#define HEART_PIN A0
#define TEMP_PIN 4

#define LORA_SS   10
#define LORA_RST  9
#define LORA_DIO0 2

// =========================
// DS18B20
// =========================

OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);

// =========================
// HEART SENSOR
// =========================

float baseline = 0;
float filtered = 0;

float previousSignal = 0;

unsigned long lastBeat = 0;
unsigned long lastSample = 0;

bool pulseHigh = false;

// Store recent BPM values
float bpmValues[5];
int bpmIndex = 0;
int bpmNumber = 0;

float stableBPM = 0;

// =========================
// SETTINGS
// =========================

const unsigned long SAMPLE_DELAY = 10;

// Heartbeat interval limits
const unsigned long MIN_INTERVAL = 450;
const unsigned long MAX_INTERVAL = 1500;

// Detection threshold
const float THRESHOLD = 3.0;

// Send every 5 seconds
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 5000;


// =================================================
// ADD BPM
// =================================================

void addBPM(float bpm) {

  bpmValues[bpmIndex] = bpm;

  bpmIndex++;

  if (bpmIndex >= 5) {
    bpmIndex = 0;
  }

  if (bpmNumber < 5) {
    bpmNumber++;
  }


  // Calculate average

  float total = 0;

  for (int i = 0; i < bpmNumber; i++) {
    total += bpmValues[i];
  }

  stableBPM = total / bpmNumber;
}


// =================================================
// HEART SENSOR
// =================================================

void readHeart() {

  if (millis() - lastSample < SAMPLE_DELAY) {
    return;
  }

  lastSample = millis();


  // Read sensor

  int raw = analogRead(HEART_PIN);


  // Smooth raw signal

  filtered =
    filtered * 0.90 +
    raw * 0.10;


  // Slowly track background

  baseline =
    baseline * 0.995 +
    filtered * 0.005;


  // Remove background

  float signal =
    filtered - baseline;


  // ------------------------------------------------
  // Detect a positive pulse
  // ------------------------------------------------

  if (!pulseHigh &&
      signal > THRESHOLD) {

    pulseHigh = true;

    unsigned long now = millis();


    if (lastBeat != 0) {

      unsigned long interval =
        now - lastBeat;


      if (interval >= MIN_INTERVAL &&
          interval <= MAX_INTERVAL) {

        float bpm =
          60000.0 / interval;


        addBPM(bpm);


        Serial.print("BPM: ");
        Serial.println(stableBPM, 1);
      }
    }


    lastBeat = now;
  }


  // ------------------------------------------------
  // Wait until signal drops again
  // ------------------------------------------------

  if (pulseHigh &&
      signal < THRESHOLD * 0.3) {

    pulseHigh = false;
  }


  previousSignal = signal;
}


// =================================================
// TEMPERATURE
// =================================================

float readTemperature() {

  sensors.requestTemperatures();

  float temp =
    sensors.getTempCByIndex(0);

  if (temp == DEVICE_DISCONNECTED_C) {

    Serial.println(
      "Temperature sensor not found"
    );

    return -127;
  }

  return temp;
}


// =================================================
// SEND LORA
// =================================================

void sendData() {

  if (bpmNumber == 0) {

    Serial.println(
      "Waiting for BPM..."
    );

    return;
  }


  float temperature =
    readTemperature();


  if (temperature == -127) {
    return;
  }


  String packet =
    "COW_001," +
    String(temperature, 1) +
    "," +
    String(stableBPM, 1);


  LoRa.beginPacket();

  LoRa.print(packet);

  LoRa.endPacket();


  Serial.print("Temperature: ");
  Serial.print(temperature, 1);

  Serial.print(" C | BPM: ");
  Serial.println(stableBPM, 1);

  Serial.print("Sent: ");
  Serial.println(packet);
}


// =================================================
// SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  delay(1000);


  Serial.println();
  Serial.println("==============================");
  Serial.println("KY-039 HUMAN HEART DEMO");
  Serial.println("==============================");
  Serial.println("Place finger gently on sensor");
  Serial.println("Keep finger still");
  Serial.println();


  // Temperature

  sensors.begin();


  // Establish heart baseline

  long total = 0;

  for (int i = 0; i < 300; i++) {

    total += analogRead(HEART_PIN);

    delay(5);
  }


  baseline =
    total / 300.0;

  filtered =
    baseline;


  // LoRa

  LoRa.setPins(
    LORA_SS,
    LORA_RST,
    LORA_DIO0
  );


  Serial.println("Starting LoRa...");


  if (!LoRa.begin(433E6)) {

    Serial.println("LoRa FAILED");

    while (true) {
      delay(1000);
    }
  }


  Serial.println("LoRa READY");
  Serial.println();
}


// =================================================
// LOOP
// =================================================

void loop() {

  readHeart();


  if (millis() - lastSend >= SEND_INTERVAL) {

    lastSend = millis();

    sendData();
  }
}
