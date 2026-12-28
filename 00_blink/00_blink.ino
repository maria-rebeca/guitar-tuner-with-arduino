void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);  // aprinde
  delay(100);                       // așteaptă 100 ms
  digitalWrite(LED_BUILTIN, LOW);   // stinge
  delay(900);                       // așteaptă 900 ms

}
