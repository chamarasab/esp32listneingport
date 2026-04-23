#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const uint8_t SDA_PIN = 8;
const uint8_t SCL_PIN = 9;

LiquidCrystal_I2C* lcd = nullptr;
uint8_t lcdAddr = 0;
unsigned long lastToggleMs = 0;
bool backlightOn = true;

uint8_t findLcdAddress() {
  const uint8_t common[] = {0x27, 0x3F};
  for (uint8_t i = 0; i < sizeof(common); i++) {
    Wire.beginTransmission(common[i]);
    if (Wire.endTransmission() == 0) {
      return common[i];
    }
  }

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      return addr;
    }
  }
  return 0;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.println();
  Serial.println("LCD power check start");

  lcdAddr = findLcdAddress();
  if (lcdAddr == 0) {
    Serial.println("No I2C LCD found. Check VCC/GND/SDA/SCL.");
    return;
  }

  Serial.print("I2C device found at 0x");
  Serial.println(lcdAddr, HEX);

  lcd = new LiquidCrystal_I2C(lcdAddr, 16, 2);
  lcd->init();
  lcd->backlight();
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print("LCD FOUND");
  lcd->setCursor(0, 1);
  lcd->print("ADDR 0x");
  lcd->print(lcdAddr, HEX);
}

void loop() {
  if (lcd == nullptr) {
    delay(1000);
    return;
  }

  if (millis() - lastToggleMs > 1000UL) {
    lastToggleMs = millis();
    backlightOn = !backlightOn;

    if (backlightOn) {
      lcd->backlight();
      Serial.println("Backlight ON");
    } else {
      lcd->noBacklight();
      Serial.println("Backlight OFF");
    }

    lcd->setCursor(0, 0);
    lcd->print(backlightOn ? "BACKLIGHT ON " : "BACKLIGHT OFF");
  }
}
