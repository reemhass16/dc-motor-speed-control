// Step 2: Photo-interrupter pulse counting test
const int SENSOR = 2;
volatile unsigned long pulses = 0;

void countPulse() {
  pulses++;
}

void setup() {
  pinMode(SENSOR, INPUT);
  attachInterrupt(digitalPinToInterrupt(SENSOR), countPulse, RISING);
  Serial.begin(115200);
  Serial.println("Block and unblock the sensor slot...");
}

void loop() {
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 500) {
    lastPrint = millis();
    noInterrupts();
    unsigned long count = pulses;
    interrupts();
    Serial.print("Total pulses: ");
    Serial.print(count);
    Serial.print("   Sensor now: ");
    Serial.println(digitalRead(SENSOR) ? "HIGH" : "LOW");
  }
}