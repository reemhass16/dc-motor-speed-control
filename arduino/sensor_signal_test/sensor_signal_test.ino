// sensor_signal_test.ino
// Shows how strong the encoder signal is at each speed.
// Extra wire: KY-010 signal (S) -> A0, in addition to its existing pin 2 connection.
// Type a PWM value (0-255) in the Serial Monitor. Every 250 ms it prints
// the lowest and highest A0 reading seen (0 = 0 V, 1023 = 5 V).
// A good signal swings close to both ends (e.g. min < 200, max > 800).

const int EN = 9;
const int IN1 = 8;
const int IN2 = 7;
const int SIG = A0;

int pwm = 0;
int vMin = 1023;
int vMax = 0;
unsigned long lastPrint = 0;

void setup() {
  pinMode(EN, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(EN, 0);
  Serial.begin(115200);
  Serial.println("pwm,min,max,swing");
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      pwm = constrain(line.toInt(), 0, 255);
      analogWrite(EN, pwm);
    }
  }

  int v = analogRead(SIG);
  if (v < vMin) vMin = v;
  if (v > vMax) vMax = v;

  if (millis() - lastPrint >= 250) {
    lastPrint = millis();
    Serial.print(pwm);  Serial.print(",");
    Serial.print(vMin); Serial.print(",");
    Serial.print(vMax); Serial.print(",");
    Serial.println(vMax - vMin);
    vMin = 1023;
    vMax = 0;
  }
}