// Step 1: Open-loop motor test with L293D
const int EN  = 9;   // PWM speed control
const int IN1 = 8;   // direction
const int IN2 = 7;   // direction

void setup() {
  pinMode(EN, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  digitalWrite(IN1, HIGH);   // spin forward
  digitalWrite(IN2, LOW);
  Serial.begin(115200);
  Serial.println("Type a PWM value 0-255 and press Enter:");
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      int pwm = constrain(line.toInt(), 0, 255);
      analogWrite(EN, pwm);
      Serial.print("PWM set to: ");
      Serial.println(pwm);
    }
  }
}