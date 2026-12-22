/*
  OCEANOGRAPHY MONITORING STATION
  ESP32 DOIT DEVKIT V1
  Version 1.6 (Wi-Fi Hotspot -> Google Sheets)

  Data logging : 60 seconds
  Communication: Wi-Fi + Google Sheets + Micro SD + LoRa + SIM800L

  Catatan keamanan:
  Ganti placeholder WIFI_SSID, WIFI_PASSWORD, dan SCRIPT_URL sebelum upload.
  Jangan mengunggah kredensial asli ke repository publik GitHub.
*/

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <LoRa.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include <OneWire.h>
#include <DallasTemperature.h>
#include <TinyGPS++.h>
#include <RTClib.h>

#include <Adafruit_Sensor.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

// ==================================================
// 1. KONFIGURASI WI-FI & GOOGLE SHEETS
// ==================================================
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Tempel URL Web App Google Apps Script yang berakhiran /exec
const char* SCRIPT_URL    = "YOUR_GOOGLE_APPS_SCRIPT_URL";

// ==================================================
// 2. PIN CONFIGURATION
// ==================================================
#define SDA_PIN 21
#define SCL_PIN 22

#define ONE_WIRE_PIN 4
#define PH_PIN 34

#define SCK_PIN 18
#define MISO_PIN 19
#define MOSI_PIN 23

#define SD_CS 13

#define LORA_CS 25
#define LORA_RST 27
#define LORA_DIO0 26

#define GPS_RX 16
#define GPS_TX 17

#define SIM_RX 32
#define SIM_TX 33

// ==================================================
// 3. OBJECT INITIALIZATION
// ==================================================
OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature waterSensor(&oneWire);
TinyGPSPlus gps;
RTC_DS3231 rtc;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

HardwareSerial GPSserial(2);
HardwareSerial SIMserial(1);

// ==================================================
// 4. VARIABLES
// ==================================================
const unsigned long LOG_INTERVAL = 60000;
unsigned long previousLog = 0;

bool sdReady = false;
bool loraReady = false;
bool rtcReady = false;
bool ahtReady = false;
bool bmpReady = false;
bool gsmReady = false;

float waterTemp = NAN;
float phVoltage = NAN;
float airTemp = NAN;
float humidity = NAN;
float pressure = NAN;
double latitude = 0;
double longitude = 0;
String timestamp;

// ==================================================
// 5. SIM800L AT COMMAND
// ==================================================
String sendAT(String command, unsigned long timeout = 2000) {
  while (SIMserial.available()) SIMserial.read();
  SIMserial.println(command);

  String response = "";
  unsigned long start = millis();
  while (millis() - start < timeout) {
    while (SIMserial.available()) response += (char)SIMserial.read();
    if (response.indexOf("OK") >= 0 || response.indexOf("ERROR") >= 0) break;
    delay(5);
  }
  Serial.print("SIM800L: ");
  Serial.println(response.length() > 0 ? response : "(no response)");
  return response;
}

// ==================================================
// 6. WIFI HELPER
// ==================================================
void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WIFI CONNECTED! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WIFI FAILED (cek band 2.4 GHz & password)");
  }
}

// ==================================================
// 7. SENSOR READING
// ==================================================
void readWaterTemperature() {
  waterSensor.requestTemperatures();
  float value = waterSensor.getTempCByIndex(0);
  waterTemp = (value != DEVICE_DISCONNECTED_C) ? value : NAN;
}

void readPHSensor() {
  int raw = analogRead(PH_PIN);
  phVoltage = (raw / 4095.0) * 3.3;
}

void readAtmosphericSensor() {
  if (ahtReady) {
    sensors_event_t humidityEvent, tempEvent;
    aht.getEvent(&humidityEvent, &tempEvent);
    airTemp = tempEvent.temperature;
    humidity = humidityEvent.relative_humidity;
  }
  if (bmpReady) {
    pressure = bmp.readPressure() / 100.0;
  }
}

void readGPS() {
  while (GPSserial.available()) gps.encode(GPSserial.read());
  if (gps.location.isValid() && gps.location.age() < 5000) {
    latitude = gps.location.lat();
    longitude = gps.location.lng();
  }
}

void updateTimestamp() {
  if (!rtcReady) {
    timestamp = "RTC_ERROR";
    return;
  }
  DateTime now = rtc.now();
  char buffer[25];
  snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
           now.year(), now.month(), now.day(),
           now.hour(), now.minute(), now.second());
  timestamp = String(buffer);
}

String buildCSV() {
  String csv = "";
  csv += timestamp + ",";
  csv += String(latitude, 6) + ",";
  csv += String(longitude, 6) + ",";
  csv += String(waterTemp, 2) + ",";
  csv += String(phVoltage, 3) + ",";
  csv += String(airTemp, 2) + ",";
  csv += String(humidity, 2) + ",";
  csv += String(pressure, 2);
  return csv;
}

// ==================================================
// 8. SAVE & TRANSMIT
// ==================================================
void saveToSD(String csvData) {
  if (!sdReady) return;
  File file = SD.open("/ocean_data.csv", FILE_APPEND);
  if (!file) {
    Serial.println("SD WRITE ERROR");
    return;
  }
  file.println(csvData);
  file.close();
  Serial.println("DATA SAVED TO MICRO SD");
}

void transmitLoRa(String csvData) {
  if (!loraReady) return;
  LoRa.beginPacket();
  LoRa.print(csvData);
  Serial.println(LoRa.endPacket() == 1 ? "LORA OK" : "LORA FAILED");
}

void sendToGoogleSheets() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    if (WiFi.status() != WL_CONNECTED) return;
  }

  String safeTime = timestamp;
  safeTime.replace(" ", "%20");

  String url = String(SCRIPT_URL) +
               "?timestamp=" + safeTime +
               "&lat=" + String(latitude, 6) +
               "&lon=" + String(longitude, 6) +
               "&wtemp=" + (isnan(waterTemp) ? "nan" : String(waterTemp, 2)) +
               "&phv=" + String(phVoltage, 3) +
               "&atemp=" + (isnan(airTemp) ? "nan" : String(airTemp, 2)) +
               "&hum=" + (isnan(humidity) ? "nan" : String(humidity, 2)) +
               "&press=" + (isnan(pressure) ? "nan" : String(pressure, 2));

  WiFiClientSecure client;
  client.setInsecure(); // lewati verifikasi sertifikat SSL agar enteng

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (http.begin(client, url)) {
    int httpCode = http.GET();
    Serial.printf("GOOGLE SHEETS HTTP CODE: %d\n", httpCode);
    if (httpCode > 0) {
      Serial.println("SHEETS RESP: " + http.getString());
    }
    http.end();
  } else {
    Serial.println("GOOGLE SHEETS CONNECT FAILED");
  }
}

void checkGSM() {
  String response = sendAT("AT");
  gsmReady = response.indexOf("OK") >= 0;
  Serial.println(gsmReady ? "SIM800L READY" : "SIM800L NOT RESPONDING");
}

void initializeSensors() {
  waterSensor.begin();
  rtcReady = rtc.begin();
  if (rtcReady && rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  ahtReady = aht.begin();
  bmpReady = bmp.begin(0x76);
  if (!bmpReady) bmpReady = bmp.begin(0x77);

  Serial.printf("RTC: %s | AHT20: %s | BMP280: %s\n",
                rtcReady ? "OK" : "ERR",
                ahtReady ? "OK" : "ERR",
                bmpReady ? "OK" : "ERR");
}

// ==================================================
// 9. SETUP & LOOP
// ==================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== OCEANOGRAPHY SYSTEM v1.6 (WIFI -> SHEETS) ===");

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setTimeOut(100);

  analogReadResolution(12);
  analogSetPinAttenuation(PH_PIN, ADC_11db);

  GPSserial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  SIMserial.begin(9600, SERIAL_8N1, SIM_RX, SIM_TX);

  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  pinMode(LORA_CS, OUTPUT);
  digitalWrite(LORA_CS, HIGH);

  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN);

  initializeSensors();

  sdReady = SD.begin(SD_CS, SPI);
  if (sdReady) {
    Serial.println("MICRO SD READY");
    if (!SD.exists("/ocean_data.csv")) {
      File file = SD.open("/ocean_data.csv", FILE_WRITE);
      if (file) {
        file.println("Timestamp,Latitude,Longitude,WaterTemp,PHVoltage,AirTemp,Humidity,Pressure");
        file.close();
      }
    }
  } else {
    Serial.println("MICRO SD ERROR");
  }

  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  loraReady = LoRa.begin(433E6);
  if (loraReady) {
    LoRa.setSyncWord(0x12);
    LoRa.setTxPower(10);
    Serial.println("LORA READY");
  }

  connectWiFi();

  Serial.println("SYSTEM READY");
  previousLog = millis() - LOG_INTERVAL;
}

void loop() {
  readGPS();

  if (millis() - previousLog >= LOG_INTERVAL) {
    previousLog = millis();
    Serial.println("\n========== NEW DATA ==========");

    readGPS();
    readWaterTemperature();
    readPHSensor();
    readAtmosphericSensor();
    updateTimestamp();

    String csvData = buildCSV();
    Serial.println("CSV: " + csvData);

    saveToSD(csvData);
    sendToGoogleSheets();
    transmitLoRa(csvData);
    checkGSM();

    Serial.println("==============================");
  }
}
