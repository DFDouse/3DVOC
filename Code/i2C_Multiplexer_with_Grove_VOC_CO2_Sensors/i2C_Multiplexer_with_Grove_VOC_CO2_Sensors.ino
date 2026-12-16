#include <Wire.h>

extern "C" {
#include "sensirion_common.h"
#include "sgp30.h"
}

#define TCA_ADDR 0x70

// Select TCA9548A channel
void tcaSelect(uint8_t channel) {
    if (channel > 7) return;

    Wire.beginTransmission(TCA_ADDR);
    Wire.write(1 << channel);
    Wire.endTransmission();
}

void setup() {
    Serial.begin(115200);
    Wire.begin();

    // ----- Sensor on channel 0 -----
    tcaSelect(0);

    if (sgp_probe() != STATUS_OK) {
        Serial.println("SGP30 #0 not found");
    } else {
        sgp_iaq_init();
        Serial.println("SGP30 #0 ready");
    }

    // ----- Sensor on channel 1 -----
    tcaSelect(1);

    if (sgp_probe() != STATUS_OK) {
        Serial.println("SGP30 #1 not found");
    } else {
        sgp_iaq_init();
        Serial.println("SGP30 #1 ready");
    }
}

void loop() {

    u16 tvoc, eco2;

    // ===== Read sensor on channel 0 =====
    tcaSelect(0);

    if (sgp_measure_iaq_blocking_read(&tvoc, &eco2) == STATUS_OK) {

        Serial.println("Sensor 0");

        Serial.print("TVOC: ");
        Serial.print(tvoc);
        Serial.println(" ppb");

        Serial.print("eCO2: ");
        Serial.print(eco2);
        Serial.println(" ppm");
    }

    // ===== Read sensor on channel 1 =====
    tcaSelect(1);

    if (sgp_measure_iaq_blocking_read(&tvoc, &eco2) == STATUS_OK) {

        Serial.println("Sensor 1");

        Serial.print("TVOC: ");
        Serial.print(tvoc);
        Serial.println(" ppb");

        Serial.print("eCO2: ");
        Serial.print(eco2);
        Serial.println(" ppm");
    }

    delay(1000);
}