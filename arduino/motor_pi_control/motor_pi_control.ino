// motor_pi_control.ino
// Closed-loop PI speed control of the DC motor using the encoder.
// Type a target speed in rad/s in the Serial Monitor (e.g. 600) and press Enter.
// Type 0 to stop. Prints: time_ms,target,speed,pwm every 20 ms.
//
// Wiring (same as before):
//   L293D EN (pin 1) -> Arduino 9, IN1 -> 8, IN2 -> 7
//   Encoder signal -> Arduino 2, with the 10 kOhm pull-up to 5 V
//   Motor supply 6.0 V on L293D pin 8

const int EN = 9;
const int IN1 = 8;
const int IN2 = 7;
const int SENSOR = 2;

// ---- Encoder ----
const int SLOTS = 20;
const unsigned long MIN_GAP_US = 100;   // glitch filter
volatile unsigned long pulses = 0;
volatile unsigned long lastPulseUs = 0;

// ---- Controller (same values as motor_params_hw.m) ----
const float Kp = 0.353;         // PWM per rad/s
const float Ki = 1.333;         // PWM per rad
const float PWM_OFFSET = 55;    // deadband offset (stopping threshold)
const int   KICK_PWM = 150;     // short burst to break static friction
const float TS = 0.02;          // sample time (s)
const unsigned long TS_MS = 20;
const float ALPHA = 0.4;        // speed low-pass filter (0..1, higher = less filtering)

float target = 0;     // rad/s
float speedF = 0;     // filtered speed, rad/s
float integ = 0;      // integrator state (PWM units)
int pwmOut = 0;
unsigned long lastMs = 0;

void countPulse() {
  unsigned long now = micros();
  if (now - lastPulseUs >= MIN_GAP_US) {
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
  Serial.setTimeout(10);
  Serial.println("Type a target speed in rad/s (0 to stop) and press Enter.");
  Serial.println("time_ms,target,speed,pwm");
  lastMs = millis();
}

void loop() {
  // ---- New target from the Serial Monitor ----
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      target = constrain(line.toFloat(), 0, 1100);
    }
  }

  // ---- Control loop every 20 ms ----
  unsigned long nowMs = millis();
  if (nowMs - lastMs >= TS_MS) {
    float dt = (nowMs - lastMs) / 1000.0;
    lastMs = nowMs;

    noInterrupts();
    unsigned long count = pulses;
    pulses = 0;
    interrupts();

    float speedRaw = (count / (float)SLOTS) * 2.0 * PI / dt;   // rad/s
    speedF = ALPHA * speedRaw + (1.0 - ALPHA) * speedF;

    if (target <= 0) {
      // Stop: motor off, reset the controller
      pwmOut = 0;
      integ = 0;
    } else {
      float err = target - speedF;
      float u = PWM_OFFSET + Kp * err + integ;

      // Clamping anti-windup: only integrate when not saturated,
      // or when the error would pull the output back into range
      bool satHigh = (u >= 255 && err > 0);
      bool satLow  = (u <= 0   && err < 0);
      if (!satHigh && !satLow) {
        integ += Ki * err * dt;
      }

      u = PWM_OFFSET + Kp * err + integ;
      pwmOut = (int)constrain(u, 0, 255);

      // Kick-start: if the motor is stopped, give it a short burst
      if (count == 0 && pwmOut < KICK_PWM) {
        pwmOut = KICK_PWM;
      }
    }

    analogWrite(EN, pwmOut);

    Serial.print(nowMs);       Serial.print(",");
    Serial.print(target, 0);   Serial.print(",");
    Serial.print(speedF, 1);   Serial.print(",");
    Serial.println(pwmOut);
  }
}
