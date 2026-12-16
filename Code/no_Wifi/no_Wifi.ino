#include <Arduino.h>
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
bool sgp0_ok = false;
bool sgp1_ok = false;

// Temp Sensor
#include <OneWire.h>
#include <DallasTemperature.h>
#define ONE_WIRE_BUS 4   // DS18B20 data pin
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

void drawScreen(float tempPrint0, u16 tvoc0, u16 eco20, u16 tvoc1, u16 eco21) {
    oled.setCursor(0, 0);
    oled.println("Printer Sensor");

    oled.setCursor(0, 2);
    oled.print("tempPrint0: ");
    oled.print(tempPrint0);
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

void setup() {
  Serial.begin(9600);
  Serial.println("Awake");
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
    sgp0_ok = true;
  }

  tcaSelect(1);
  if (sgp_probe() == STATUS_OK) {
    sgp_iaq_init();
    Serial.println("SGP30 #1 ready");
    sgp1_ok = true;
  }

  // OneWire sensors
  sensors.begin();
  int count = sensors.getDeviceCount();
  Serial.print("DS18B20 count: ");
  Serial.println(count);

  oled.clear();
}

void loop() {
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
  Serial.println(sgp0_ok);
  if (sgp0_ok) {
    tcaSelect(0);
    sgp_measure_iaq_blocking_read(&tvoc0, &eco20);
  } 
  else {
    tvoc0 = 0;
    eco20 = 0;
    Serial.println("VOC sensor0 not installed");
  }
  // Update Sensor 1
  Serial.println(sgp1_ok);
  if (sgp1_ok) {
    tcaSelect(1);
    sgp_measure_iaq_blocking_read(&tvoc1, &eco21);
  } 
  else {
    tvoc1 = 0;
    eco21 = 0;
    Serial.println("VOC sensor1 not installed");
  }
  //Update Display
  drawScreen(tempPrint0, tvoc0, eco20, tvoc1, eco21);
  Serial.print("Temp0=");
  Serial.print(tempPrint0);
  Serial.print(" TVOC0=");
  Serial.print(tvoc0);
  Serial.print(" eCO2_0=");
  Serial.print(eco20);
  Serial.print(" TVOC1=");
  Serial.print(tvoc1);
  Serial.print(" eCO2_1=");
  Serial.println(eco21);
  delay(1000);
}

