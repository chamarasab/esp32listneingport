#include <Arduino.h>
#include <Wire.h>

#if defined(ESP8266)
const uint8_t I2C_SDA_PIN = D2;
const uint8_t I2C_SCL_PIN = D1;
#else
const uint8_t I2C_SDA_PIN = 21;
const uint8_t I2C_SCL_PIN = 22;
#endif

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  Serial.println();
  Serial.println("I2C scanner starting...");
  Serial.print("SDA pin: ");
  Serial.println(I2C_SDA_PIN);
  Serial.print("SCL pin: ");
  Serial.println(I2C_SCL_PIN);
}

void loop() {
  byte error;
  byte address;
  int found = 0;

  Serial.println("Scanning I2C bus...");

  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("Found I2C device at 0x");
      if (address < 16) {
        Serial.print('0');
      }
      Serial.println(address, HEX);
      found++;
    }
  }

  if (found == 0) {
    Serial.println("No I2C devices found");
  }

  Serial.println("---");
  delay(3000);
}
