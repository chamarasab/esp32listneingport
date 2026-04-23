void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  delay(800);
  Serial.println("UNO_HEALTH_CHECK_START");
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("UNO_HEALTH_OK: LED ON");
  delay(500);

  digitalWrite(LED_BUILTIN, LOW);
  Serial.println("UNO_HEALTH_OK: LED OFF");
  delay(500);
}
