#include <Arduino.h>
//NeoPixel
#include <Adafruit_NeoPixel.h>
#ifdef __AVR__
#include <avr/power.h>  // Required for 16 MHz Adafruit Trinket
#endif

#define PIN_NEO_PIXEL 3  // Arduino pin that connects to NeoPixel
#define NUM_PIXELS  73   // The number of LEDs (pixels) on NeoPixel

#define DELAY_INTERVAL 250  // 250ms pause between each pixel

Adafruit_NeoPixel NeoPixel(NUM_PIXELS, PIN_NEO_PIXEL, NEO_GRB + NEO_KHZ800);
// i2C
#include <Wire.h>
// Display i2C
#include "SSD1306Ascii.h"
#include "SSD1306AsciiWire.h"
#define Display_I2C_ADDRESS 0x3C
SSD1306AsciiWire oled;
// VOC Sensor i2C
extern "C" {
  #include "sensirion_common.h"
  #include "sgp30.h"
}
#define TCA_ADDR 0x70

// Temp Sensor
#include <OneWire.h>
#include <DallasTemperature.h>
#define ONE_WIRE_BUS 4   // DS18B20 data pin
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Thingsboard
#include <WiFi.h>
#include <PubSubClient.h>
const char* WIFI_SSID = "ASU-IoT";
const char* WIFI_PASS = "T3D110TPr0j3ct";
const char* MQTT_SERVER = "10.10.100.199";
const int MQTT_PORT = 1883;
const char* TOKEN = "rmcVlonmvPaiXB9VgkgM";
const char* TELEMETRY_TOPIC = "v1/devices/me/telemetry";
WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastPublish = 0;
const unsigned long publishInterval = 10000;  // 10 seconds

void drawScreen(float tempC, u16 tvoc0, u16 eco20, u16 tvoc1, u16 eco21) {
    oled.setCursor(0, 0);
    oled.println("Printer Sensor");

    oled.setCursor(0, 2);
    oled.print("Temp1: ");
    oled.print(tempC);
    oled.println(" C");

    oled.setCursor(0, 4);
    oled.print("S0 TVOC:");
    oled.print(tvoc0);
    oled.print(" CO2:");
    oled.println(eco20);

    oled.setCursor(0, 6);
    oled.print("S1 TVOC:");
    oled.print(tvoc1);
    oled.print(" CO2:");
    oled.println(eco21);
}

// Select TCA9548A channel
void tcaSelect(uint8_t channel) {
    if (channel > 7) return;

    Wire.beginTransmission(TCA_ADDR);
    Wire.write(1 << channel);
    Wire.endTransmission();
}

//ThingsBoard
void connectWiFi() {
  Serial.print("Connecting to Wi-Fi: ");
  oled.println("WIFI Connecting");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}


void connectMQTT() {
  client.setServer(MQTT_SERVER, MQTT_PORT);

  while (!client.connected()) {
    Serial.print("Connecting to MQTT...");

    String clientId = "ESP32S3-";
    clientId += String((uint32_t)ESP.getEfuseMac(), HEX);

   
    if (client.connect(clientId.c_str(), TOKEN, NULL)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(9600);
  Serial.println("Awake");

  //NeoPixle
  NeoPixel.begin();  // INITIALIZE NeoPixel strip object (REQUIRED)
  for (int i = 0; i < NUM_PIXELS; i++) {
    NeoPixel.setPixelColor(i, NeoPixel.Color(0, 0, 50));
  }
NeoPixel.show();

delay(3000);
  // Initialsise i2C
  Wire.begin();

  // Display
  oled.begin(&Adafruit128x64, Display_I2C_ADDRESS);
  oled.setFont(Arial_bold_14);

  // VOC sensors
  tcaSelect(0);
  if (sgp_probe() == STATUS_OK) {
    sgp_iaq_init();
    Serial.println("SGP30 #0 ready");
    //sgp0_ok = true;
  }

  tcaSelect(1);
  if (sgp_probe() == STATUS_OK) {
    sgp_iaq_init();
    Serial.println("SGP30 #1 ready");
    //sgp1_ok = true;
  }

  // OneWire sensors
  sensors.begin();
  int count = sensors.getDeviceCount();
  Serial.print("DS18B20 count: ");
  Serial.println(count);

  oled.clear();

  // ThingsBoard
  connectWiFi();
  connectMQTT();
}
#define RED 255,0,0
#define BLUE 0,0,255

void loop() {
  //NeoPixel.clear();  // set all pixel colors to 'off'. It only takes effect if pixels.show() is called#
  NeoPixel.setPixelColor(NUM_PIXELS, NeoPixel.Color(BLUE));
  NeoPixel.show(); 

  if (WiFi.status() != WL_CONNECTED) {
      connectWiFi();
  }
  if (!client.connected()) {
      connectMQTT();
  }
  client.loop();
  
  unsigned long now = millis();
  if (now - lastPublish >= publishInterval) {
    lastPublish = now;
    sensors.requestTemperatures();
    float tempPrint0 = sensors.getTempCByIndex(0);
    float tempPrint1 = sensors.getTempCByIndex(1);
    float tempPrint2 = sensors.getTempCByIndex(2);
    float tempBackground3 = sensors.getTempCByIndex(3);
    float tempBackground4 = sensors.getTempCByIndex(4);

    Serial.print("TempPrint0: ");
    Serial.println(tempPrint0);
    Serial.print("TempPrint1: ");
    Serial.println(tempPrint1);
    Serial.print("TempPrint2: ");
    Serial.println(tempPrint2);
    Serial.print("tempBackground3: ");
    Serial.println(tempBackground3);
    Serial.print("tempBackground4: ");
    Serial.println(tempBackground4);

    u16 tvoc0 = 0, eco20 = 0;
    u16 tvoc1 = 0, eco21 = 0;
  // Update Sensor 0
    tcaSelect(0);
    if (sgp_measure_iaq_blocking_read(&tvoc0, &eco20) != STATUS_OK) {
        Serial.println("Sensor 0 read failed");
    }

    // Update Sensor 1
    tcaSelect(1);
    if (sgp_measure_iaq_blocking_read(&tvoc1, &eco21) != STATUS_OK) {
        Serial.println("Sensor 1 read failed");
    }

    if (tvoc0 >= 1000){
      NeoPixel.clear();
      NeoPixel.setPixelColor(NUM_PIXELS, NeoPixel.Color(RED));
      NeoPixel.show();                    
    }

    // Update Display
    drawScreen(tempPrint0, tvoc0, eco20, tvoc1, eco21);

    // Create JSON payload
    char payload[256];

    snprintf(payload, sizeof(payload),
            "{"
            "\"temperature0\":%.2f,"
            "\"temperature1\":%.2f,"
            "\"temperature2\":%.2f,"
            "\"temperature3\":%.2f,"
            "\"sensor0_tvoc\":%u,"
            "\"sensor0_eco2\":%u,"
            "\"sensor1_tvoc\":%u,"
            "\"sensor1_eco2\":%u"
            "}",
            tempPrint0,
            tempPrint1,
            tempPrint2,
            tempBackground3,
            tvoc0,
            eco20,
            tvoc1,
            eco21);

    Serial.print("Publishing: ");
    Serial.println(payload);

    // Publish telemetry
    if (client.publish(TELEMETRY_TOPIC, payload)) {
        Serial.println("Telemetry sent successfully");
    } else {
        Serial.println("Telemetry publish failed");
    }
  }
}
