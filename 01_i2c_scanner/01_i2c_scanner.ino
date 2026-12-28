#include <Wire.h> 

void setup() {
  Serial.begin(9600);
  Wire.begin();
  Serial.println("Caut...");
  for (byte adresa = 1; adresa < 127; adresa++) {
  Wire.beginTransmission(adresa);
  if (Wire.endTransmission() == 0) {  // 0 = a raspuns cineva
    Serial.print("Gasit la 0x");
    Serial.println(adresa, HEX);
    }
  }
  Serial.println("Gata");
}

void loop() {
}
