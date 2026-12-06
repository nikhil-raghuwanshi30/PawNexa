
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <math.h>

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <TinyGPSPlus.h>

// =====================================
// 1. WIFI AND SERVER SETTINGS
// =====================================

const char* WIFI_SSID = "Redmi";
const char* WIFI_PASSWORD = "12345678";

const char* SERVER_URL =
  "http://192.168.43.191:8000/api/sensor-data";

const char* DEVICE_TOKEN = "JeGrmBiSuvZKoWlKn9eWX1Q3jhoHh12jhg7D5ukRI-w";

// =====================================
// 2. SENSOR PINS
// These are GPIO numbers, not D-labels.
// =====================================

#define DHT_PIN 4
#define DHT_TYPE DHT11

#define SDA_PIN 21
#define SCL_PIN 22

// GPS module TX -> ESP32 GPIO16
// GPS module RX -> ESP32 GPIO17
#define GPS_RX 16
#define GPS_TX 17

// =====================================
// 3. SENSOR OBJECTS
// =====================================

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_MPU6050 mpu;
TinyGPSPlus gps;

HardwareSerial gpsSerial(2);

bool mpuReady = false;
bool wifiStarted = false;

unsigned long previousMillis = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastStatusPrint = 0;

const unsigned long interval = 3000;
const unsigned long wifiRetryInterval = 15000;

// =====================================
// 4. WIFI EVENT HANDLER
// =====================================

void WiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  switch (event) {

    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      Serial.println("\nWiFi access point connected!");
      break;

    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println("\n========== WIFI CONNECTED ==========");
      Serial.print("ESP32 IP: ");
      Serial.println(WiFi.localIP());
      Serial.print("Signal: ");
      Serial.print(WiFi.RSSI());
      Serial.println(" dBm");
      Serial.println("====================================");
      break;

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println("\n========== WIFI DISCONNECTED ==========");
      Serial.print("Disconnect reason: ");
      Serial.println(info.wifi_sta_disconnected.reason);
      Serial.println("=======================================");
      break;

    default:
      break;
  }
}

// =====================================
// 5. WIFI SCANNER
// =====================================

void scanWiFi() {
  Serial.println("\nScanning WiFi networks...");

  WiFi.mode(WIFI_STA);
  delay(500);

  int networks = WiFi.scanNetworks();

  Serial.print("Networks found: ");
  Serial.println(networks);

  for (int i = 0; i < networks; i++) {
    Serial.print("Network: ");
    Serial.print(WiFi.SSID(i));
    Serial.print(" | Signal: ");
    Serial.print(WiFi.RSSI(i));
    Serial.println(" dBm");
  }

  WiFi.scanDelete();
  Serial.println("WiFi scan completed.");
}

// =====================================
// 6. WIFI STATUS
// =====================================

void printWiFiStatus() {
  Serial.print("WiFi Status Code: ");
  Serial.println((int)WiFi.status());

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi Connected!");
    Serial.print("ESP32 IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  }
}

// =====================================
// 7. WIFI CONNECTION
// =====================================

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  if (millis() - lastWiFiAttempt < wifiRetryInterval) {
    return;
  }

  lastWiFiAttempt = millis();

  if (!wifiStarted) {
    Serial.println("\nStarting WiFi connection...");

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    wifiStarted = true;
    Serial.println("Initial WiFi connection started.");

  } else {
    Serial.println("\nRetrying WiFi connection...");
    WiFi.reconnect();
  }
}

// =====================================
// 8. DHT11 TEST AND READING
// =====================================

bool readDHT(float &temperature, float &humidity) {

  // DHT11 needs time between readings.
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("\nDHT11 ERROR!");
    Serial.println("Check VCC, DATA, GND and GPIO pin.");
    return false;
  }

  Serial.println("\n========== DHT11 WORKING ==========");
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.println("===================================");

  return true;
}

// =====================================
// 9. GPS READING
// =====================================

void readGPS() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }
}

// =====================================
// 10. SEND SENSOR DATA
// =====================================

void sendSensorData() {

  // DHT11
  float temperature = NAN;
  float humidity = NAN;

  bool dhtWorking = readDHT(temperature, humidity);

  // MPU6050
  float acceleration = NAN;
  float activity = NAN;

  if (mpuReady) {
    sensors_event_t accel;
    sensors_event_t gyro;
    sensors_event_t temp;

    mpu.getEvent(&accel, &gyro, &temp);

    float ax = accel.acceleration.x;
    float ay = accel.acceleration.y;
    float az = accel.acceleration.z;

    acceleration =
      sqrt(ax * ax + ay * ay + az * az) / 9.80665;

    activity = fabs(acceleration - 1.0) * 100.0;
    activity = constrain(activity, 0.0, 100.0);
  }

  // GPS
  readGPS();

  bool gpsValid =
    gps.location.isValid() &&
    gps.location.age() < 10000;

  // Display DHT status
  if (!dhtWorking) {
    Serial.println("DHT11 readings unavailable.");
  }

  // Display MPU status
  if (!mpuReady) {
    Serial.println("MPU6050 unavailable.");
  }

  // Create JSON
  String json = "{";

  json += "\"pet_id\":\"PawNexa-Pet\",";
  json += "\"device_token\":\"";
  json += DEVICE_TOKEN;
  json += "\",";

  json += "\"temperature\":";
  json += isnan(temperature) ? "null" : String(temperature, 2);

  json += ",\"humidity\":";
  json += isnan(humidity) ? "null" : String(humidity, 2);

  json += ",\"activity\":";
  json += isnan(activity) ? "null" : String(activity, 2);

  json += ",\"acceleration\":";
  json += isnan(acceleration) ? "null" : String(acceleration, 3);

  json += ",\"latitude\":";
  json += gpsValid ? String(gps.location.lat(), 6) : "null";

  json += ",\"longitude\":";
  json += gpsValid ? String(gps.location.lng(), 6) : "null";

  json += "}";

  // Print all readings
  Serial.println("\n========== PAWNEXA SENSOR DATA ==========");

  Serial.print("Temperature: ");
  if (isnan(temperature)) Serial.println("ERROR");
  else {
    Serial.print(temperature);
    Serial.println(" °C");
  }

  Serial.print("Humidity: ");
  if (isnan(humidity)) Serial.println("ERROR");
  else {
    Serial.print(humidity);
    Serial.println(" %");
  }

  Serial.print("Acceleration: ");
  Serial.println(acceleration);

  Serial.print("Movement Score: ");
  Serial.println(activity);

  if (gpsValid) {
    Serial.print("Latitude: ");
    Serial.println(gps.location.lat(), 6);

    Serial.print("Longitude: ");
    Serial.println(gps.location.lng(), 6);
  } else {
    Serial.println("GPS: Waiting for satellite signal");
  }

  Serial.println("\nJSON DATA:");
  Serial.println(json);

  // Upload only when WiFi is connected
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected. Data not uploaded.");
    return;
  }

  // Send to FastAPI
  HTTPClient http;
  http.setTimeout(8000);

  if (!http.begin(SERVER_URL)) {
    Serial.println("HTTP initialization failed!");
    return;
  }

  http.addHeader("Content-Type", "application/json");

  int responseCode = http.POST(json);

  Serial.print("HTTP Response Code: ");
  Serial.println(responseCode);

  if (responseCode > 0) {
    Serial.println("Server Response:");
    Serial.println(http.getString());
  } else {
    Serial.println("Server connection failed!");
    Serial.println(http.errorToString(responseCode));
  }

  http.end();

  Serial.println("=========================================");
}

// =====================================
// 11. SETUP
// =====================================

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println("\n================================");
  Serial.println("       PAWNEXA STARTING");
  Serial.println("================================");

  WiFi.onEvent(WiFiEvent);

  // Initialize DHT11
  dht.begin();

  Serial.println("\nDHT11 Initialized!");
  Serial.println("Checking DHT11 sensor...");
  delay(2000);

  float testTemperature = dht.readTemperature();
  float testHumidity = dht.readHumidity();

  if (isnan(testTemperature) || isnan(testHumidity)) {
    Serial.println("DHT11 TEST FAILED!");
    Serial.println("Check wiring and GPIO pin.");
  } else {
    Serial.println("DHT11 TEST SUCCESSFUL!");
    Serial.print("Temperature: ");
    Serial.print(testTemperature);
    Serial.println(" °C");

    Serial.print("Humidity: ");
    Serial.print(testHumidity);
    Serial.println(" %");
  }

  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);

  // Initialize MPU6050
  if (mpu.begin(0x68, &Wire)) {
    Serial.println("\nMPU6050 Detected!");

    mpuReady = true;

    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  } else {
    Serial.println("\nMPU6050 NOT DETECTED!");
    Serial.println("Check SDA, SCL, VCC and GND.");
  }

  // Initialize GPS
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  Serial.println("\nNEO-6M GPS Initialized!");

  // Scan WiFi
  scanWiFi();

  // Start WiFi
  connectWiFi();

  Serial.println("\nPawNexa Setup Completed!");
}

// =====================================
// 12. MAIN LOOP
// =====================================

void loop() {

  // Read GPS continuously
  readGPS();

  // Print WiFi status every 5 seconds
  if (millis() - lastStatusPrint >= 5000) {
    lastStatusPrint = millis();
    printWiFiStatus();
  }

  // Retry WiFi
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  // Send readings every 3 seconds
  if (millis() - previousMillis >= interval) {
    previousMillis = millis();
    sendSensorData();
  }
}
