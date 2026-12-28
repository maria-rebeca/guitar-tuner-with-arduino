#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  lcd.init();
  lcd.backlight();

  lcd.setCursor(7, 0);
  lcd.print("E2");

  lcd.setCursor(0, 1);
  lcd.print("81.90");

  lcd.setCursor(11, 1);
  lcd.print("82.41");

}

void loop() {
  // put your main code here, to run repeatedly:

}
