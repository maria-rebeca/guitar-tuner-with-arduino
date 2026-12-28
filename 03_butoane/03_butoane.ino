#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int BUTON_INAINTE = 2;
const int BUTON_INAPOI = 3;

const int NR_CORZI = 6;
const char* note[NR_CORZI] = {"E2", "A2", "D3", "G3", "B3", "E4"};
const float referinte[NR_CORZI] = {82.41, 110.00, 146.83, 196.00, 246.94, 329.63};

int coarda = 0;
bool stareInainte = HIGH;
bool stareInapoi = HIGH;

bool aFostApasat(int pin, bool &stareVeche) {
  bool stareNoua = digitalRead(pin);
  bool apasat = (stareVeche == HIGH && stareNoua == LOW);
  if (stareNoua != stareVeche) {
    delay(20);
  }
  stareVeche = stareNoua;
  return apasat;
}

void afiseazaCoarda() {
  lcd.setCursor(7, 0);
  lcd.print(note[coarda]);

  lcd.setCursor(10, 1);
  if (referinte[coarda] < 100) {
    lcd.print(" ");              // 82.41 e mai scurt decât 110.00
  }
  lcd.print(referinte[coarda], 2);  // 2 zecimale
}

void setup() {
  pinMode(BUTON_INAINTE, INPUT_PULLUP);
  pinMode(BUTON_INAPOI, INPUT_PULLUP);

  lcd.init();
  lcd.backlight();
  afiseazaCoarda();
}

void loop() {
  if (aFostApasat(BUTON_INAINTE, stareInainte)) {
    coarda = (coarda + 1) % NR_CORZI;
    afiseazaCoarda();
  }
  if (aFostApasat(BUTON_INAPOI, stareInapoi)) {
    coarda = (coarda + NR_CORZI - 1) % NR_CORZI;
    afiseazaCoarda();
  }
}
