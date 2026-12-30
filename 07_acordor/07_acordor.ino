#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int BUTON_INAINTE = 2;
const int BUTON_INAPOI = 3;
const int LED_JOS = 5;
const int LED_OK = 6;
const int LED_SUS = 7;

const float TOLERANTA = 5.0;               // in centi
const unsigned long TIMP_PASTRARE = 1500;  // ms cat ramane ultima valoare

const int NR_CORZI = 6;
const char* note[NR_CORZI] = {"E2", "A2", "D3", "G3", "B3", "E4"};
const float referinte[NR_CORZI] = {82.41, 110.00, 146.83, 196.00, 246.94, 329.63};

volatile byte coardaCeruta = 0;            // schimbata de butoane
byte coarda = 0;                           // cea afisata acum
unsigned long ultimaMasurare = 0;

const float RATA = 16000000.0 / 128 / 13 / 2;  // ≈ 4808 citiri pe secunda
const int N = 400;                // cate citiri pastram
const int DEPL_MIN = 11;          // limita de sus, ≈ 437 Hz
const int DEPL_MAX = 72;          // limita de jos, ≈ 67 Hz
const int FEREASTRA = N - DEPL_MAX;
const int AMPLITUDINE_MIN = 150;  // sub atat consideram ca e liniste

int semnal[N];
float potrivire[DEPL_MAX + 1];

void pornesteADC() {
  ADMUX = (1 << REFS0);           // referinta 5V, pinul A0
  ADCSRB = 0;                     // conversii continue
  ADCSRA = (1 << ADEN) | (1 << ADSC) | (1 << ADATE) | 7;  // pornire, divizor 128
}

int citesteADC() {
  while (!(ADCSRA & (1 << ADIF))) {}  // asteapta urmatoarea citire
  ADCSRA |= (1 << ADIF);              // o marcheaza ca preluata
  return ADC;
}

// Returneaza frecventa in Hz sau 0 daca nu a gasit o nota clara
float masoaraFrecventa() {
  citesteADC();
  citesteADC();
  long suma = 0;
  int minim = 32767;
  int maxim = 0;
  for (int i = 0; i < N; i++) {
    int valoare = citesteADC();
    valoare += citesteADC();      // adunam cate doua, reduce zgomotul
    semnal[i] = valoare;
    suma += valoare;
    minim = min(minim, valoare);
    maxim = max(maxim, valoare);
  }
  if (maxim - minim < AMPLITUDINE_MIN) return 0;

  int medie = suma / N;
  for (int i = 0; i < N; i++) semnal[i] -= medie;

  float ceaMaiBuna = 0;
  for (int d = DEPL_MIN; d <= DEPL_MAX; d++) {
    long produs = 0;
    long energie = 0;
    for (int i = 0; i < FEREASTRA; i++) {
      long a = semnal[i];
      long b = semnal[i + d];
      produs += a * b;
      energie += a * a + b * b;
    }
    potrivire[d] = 0;
    if (energie > 0) potrivire[d] = 2.0 * produs / energie;
    if (potrivire[d] > ceaMaiBuna) ceaMaiBuna = potrivire[d];
  }
  if (ceaMaiBuna < 0.8) return 0;  // sunet neclar

  for (int d = DEPL_MIN + 1; d < DEPL_MAX; d++) {
    float st = potrivire[d - 1];
    float mij = potrivire[d];
    float dr = potrivire[d + 1];
    if (mij >= 0.9 * ceaMaiBuna && mij >= st && mij > dr) {
      float corectie = 0.5 * (st - dr) / (st - 2 * mij + dr);
      return RATA / (d + corectie);
    }
  }
  return 0;
}

void butonInainte() {
  static unsigned long ultima = 0;
  unsigned long acum = millis();
  if (acum - ultima > 30 && digitalRead(BUTON_INAINTE) == LOW) {
    coardaCeruta = (coardaCeruta + 1) % NR_CORZI;
  }
  ultima = acum;
}

void butonInapoi() {
  static unsigned long ultima = 0;
  unsigned long acum = millis();
  if (acum - ultima > 30 && digitalRead(BUTON_INAPOI) == LOW) {
    coardaCeruta = (coardaCeruta + NR_CORZI - 1) % NR_CORZI;
  }
  ultima = acum;
}

void stergeMasurarea() {
  lcd.setCursor(0, 1);
  lcd.print("--.-- ");
  digitalWrite(LED_JOS, LOW);
  digitalWrite(LED_OK, LOW);
  digitalWrite(LED_SUS, LOW);
}

void afiseazaCoarda() {
  lcd.setCursor(7, 0);
  lcd.print(note[coarda]);

  lcd.setCursor(10, 1);
  if (referinte[coarda] < 100) lcd.print(" ");
  lcd.print(referinte[coarda], 2);

  stergeMasurarea();
}

void afiseazaMasurarea(float frecventa) {
  lcd.setCursor(0, 1);
  lcd.print(frecventa, 2);
  lcd.print(" ");

  float centi = 1200.0 * log(frecventa / referinte[coarda]) / log(2.0);
  digitalWrite(LED_JOS, centi < -TOLERANTA);
  digitalWrite(LED_OK, centi >= -TOLERANTA && centi <= TOLERANTA);
  digitalWrite(LED_SUS, centi > TOLERANTA);
}

void setup() {
  pinMode(BUTON_INAINTE, INPUT_PULLUP);
  pinMode(BUTON_INAPOI, INPUT_PULLUP);
  pinMode(LED_JOS, OUTPUT);
  pinMode(LED_OK, OUTPUT);
  pinMode(LED_SUS, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(BUTON_INAINTE), butonInainte, CHANGE);
  attachInterrupt(digitalPinToInterrupt(BUTON_INAPOI), butonInapoi, CHANGE);

  lcd.init();
  lcd.backlight();
  afiseazaCoarda();
  pornesteADC();
}

void loop() {
  float frecventa = masoaraFrecventa();

  if (coarda != coardaCeruta) {            // s-a apasat un buton
    coarda = coardaCeruta;
    afiseazaCoarda();
  } else if (frecventa > 0) {
    afiseazaMasurarea(frecventa);
    ultimaMasurare = millis();
  } else if (millis() - ultimaMasurare > TIMP_PASTRARE) {
    stergeMasurarea();
  }
}