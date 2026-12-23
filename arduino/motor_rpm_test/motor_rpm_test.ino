// motor_rpm_test.ino
// Open-loop speed measurement: type a PWM value (0-255) in the Serial Monitor,
// and the motor speed is printed every 100 ms in RPM and rad/s.
// Wiring: L293D EN -> pin 9, IN1 -> pin 8, IN2 -> pin 7, KY-010 signal -> pin 2

const int EN = 9;
const int IN1 = 8;
const int IN2 = 7;
const int SENSOR = 2;

const int SLOTS = 20;                  // notches on the encoder disk
const unsigned long SAMPLE_MS = 20;   // speed update period
const unsigned long MIN_GAP_US = 100;  // ignore noise pulses closer than this

volatile unsigned long pulses = 0;
volatile unsigned long lastPulseUs = 0;

int pwm = 0;
unsigned long lastSampleMs = 0;

void countPulse() {
  unsigned long now = micros();
  if (now - lastPulseUs >= MIN_GAP_US) {   // simple glitch filter for motor noise
    pulses++;
    lastPulseUs = now;
  }
}

void setup() {
  pinMode(EN, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(SENSOR, INPUT);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(EN, 0);

  attachInterrupt(digitalPinToInterrupt(SENSOR), countPulse, RISING);

  Serial.begin(115200);
  Serial.println("Type a PWM value (0-255) and press Enter.");
  Serial.println("time_ms,pwm,pulses,rpm,rad_s");
}

void loop() {
  // Read a new PWM command from the Serial Monitor
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      pwm = constrain(line.toInt(), 0, 255);
      analogWrite(EN, pwm);
    }
  }

  // Every SAMPLE_MS, convert the pulse count to speed
  unsigned long nowMs = millis();
  if (nowMs - lastSampleMs >= SAMPLE_MS) {
    float dt = (nowMs - lastSampleMs) / 1000.0;  // seconds
    lastSampleMs = nowMs;

    noInterrupts();
    unsigned long count = pulses;
    pulses = 0;
    interrupts();

    float revPerSec = (count / (float)SLOTS) / dt;
    float rpm = revPerSec * 60.0;
    float radPerSec = revPerSec * 2.0 * PI;

    Serial.print(nowMs);     Serial.print(",");
    Serial.print(pwm);       Serial.print(",");
    Serial.print(count);     Serial.print(",");
    Serial.print(rpm, 1);    Serial.print(",");
    Serial.println(radPerSec, 2);
  }
}
