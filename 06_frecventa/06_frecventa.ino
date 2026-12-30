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
      // 5. Estimăm vârful exact, între două puncte
      float corectie = 0.5 * (st - dr) / (st - 2 * mij + dr);
      return RATA / (d + corectie);
    }
  }
  return 0;
}

void setup() {
  Serial.begin(115200);
  pornesteADC();
}

void loop() {
  float frecventa = masoaraFrecventa();
  if (frecventa > 0) {
    Serial.println(frecventa, 2);
  }
}