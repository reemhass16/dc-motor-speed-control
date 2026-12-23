# DC Motor Speed Control – From Simulation to Hardware

A DC motor speed controller designed in MATLAB/Simulink and implemented on real hardware. The project covers modeling, cascade PI control design, building a 3D-printed optical encoder, measuring the real motor, identifying a model from data, and validating the closed-loop hardware response against simulation.

**Tools:** MATLAB, Simulink, Arduino (C++), Fusion 360, 3D printing
**Hardware:** Arduino Mega 2560, L293D motor driver, kit DC motor, KY-010 photo-interrupter
**Status:** Complete

![Simulation vs. hardware](figures/sim_vs_hardware.png)

**Key result:** for a step to 600 rad/s (~5,700 RPM), the hardware reached 90% of the target in **0.23 s** (simulation: 0.22 s) and held an average of **600.2 rad/s**, within about **±2.4%**.

---

## 1. Simulation with a textbook motor model

### Motor model

The motor is modeled from one electrical equation (Kirchhoff's voltage law) and one mechanical equation (Newton's second law for rotation):

- **Electrical:** La · dIa/dt = Va − Ra·Ia − Ke·ω
- **Mechanical:** J · dω/dt = Kt·Ia − B·ω − TL

Current creates torque (Kt), and speed creates a back-EMF voltage (Ke) that opposes the current. With textbook parameters and a 12 V step, the speed settled at **1.2 rad/s** and the current at **~12 A**, matching hand calculations.

### Cascade PI controller

A fast inner loop regulates motor current, and a slower outer loop regulates speed by setting the current target. Controlling current directly gives the speed loop fast, predictable torque and lets the current be limited for protection.

![Cascade Simulink model](figures/model_cascade_pid.png)

Each PI controller was designed from the motor's physics using pole-zero cancellation:

| Loop                | Plant           | Gains            | Design rule                                                     |
|---------------------|-----------------|------------------|-----------------------------------------------------------------|
| **Current (inner)** | 1 / (La·s + Ra) | Kp = 10, Ki = 20 | Ki/Kp = Ra/La cancels the electrical pole; bandwidth ≈ 20 rad/s |
| **Speed (outer)**   | Kt / (J·s + B)  | Kp = 4, Ki = 40  | Ki/Kp = B/J cancels the mechanical pole; bandwidth ≈ 4 rad/s    |

The inner loop is 5× faster than the outer loop. Voltage is limited to ±12 V and current to ±15 A, with clamping anti-windup in both controllers.

### Simulation results

- **Current loop (alone):** 1 A step settled in ~0.25 s with no overshoot
- **Speed loop:** 0.5 rad/s step reached in ~0.7 s with ~1% overshoot, at 5 A steady current
- **Disturbance rejection:** a 0.02 N·m load step dropped the speed to ~0.38 rad/s, and it recovered by ~2.5 s. The current rose by exactly TL/Kt = 2 A to cancel the load.

![Speed step response](figures/speed_loop_step.png)
![Speed during load disturbance](figures/disturbance_speed.png)

**Integrator windup:** the first test at 1 rad/s overshot to the motor's 1.2 rad/s top speed, because the integrators kept growing while the voltage was stuck at its 12 V limit. Clamping anti-windup and a lower target fixed it.

---

## 2. Hardware build

![Hardware setup](figures/setup_closeup.jpg)

- **Motor drive:** Arduino PWM on pin 9 → L293D enable; direction on pins 8 and 7. The motor runs from a separate 6 V supply with a shared ground.
- **Speed sensing:** a 20-slot encoder disk on the motor shaft passes through a KY-010 photo-interrupter, giving 20 pulses per revolution. The Arduino counts pulses with an interrupt and converts them to rad/s every 20 ms.
- **3D-printed parts (Fusion 360):** the encoder disk (30 mm, 20 notches) and a holder that fixes the motor height and sensor position.

### Encoder debugging

The first speed readings were wrong in two ways: fake counts with the motor stopped, and counts that *dropped* as the speed went up. Logging the sensor's analog voltage showed why:

- **Alignment:** held by hand, the disk only partly covered the beam, so a stopped tooth sat right at the Arduino's HIGH threshold and noise flipped it back and forth. The slot is only ~2 mm deep, so I designed and printed a **holder** to fix the alignment.
- **Rise time:** the sensor's built-in 10 kΩ pull-up was too weak for the signal to rise fully between fast teeth. An extra **10 kΩ pull-up** (a 2.2 kΩ was too strong) gave a clean swing at every speed.

---

## 3. Measuring the real motor

| Parameter                  | Textbook model | Measured                  | Method                                   |
|----------------------------|----------------|---------------------------|------------------------------------------|
| Armature resistance, Ra    | 1 Ω            | **7.9 Ω**                 | Multimeter (probe resistance subtracted) |
| Back-EMF constant, Ke = Kt | 0.01           | **0.0036 V·s/rad**        | Ke = (V − I·Ra)/ω at full speed          |
| Time constant, τ           | —              | **0.265 s**               | Step response, PWM 0 → 150               |
| Deadband (PWM)             | —              | **55 stop, 70–120 start** | PWM sweep                                |
| Max speed (6 V supply)     | 1.2 rad/s      | **~1,185 rad/s**          | Encoder at PWM 255                       |

The coast-down after switching the motor off was nearly linear, which shows the friction is mostly **constant (Coulomb)** rather than viscous. Together with the L293D letting the motor coast during each PWM off-pulse, this meant the textbook equations didn't fit the real motor well.

---

## 4. Model identification and controller design

Instead of forcing the textbook model to fit, I identified the model directly from the measured data: a **static map from PWM to steady speed** (which captures the deadband and saturation) followed by a **first-order lag** with τ = 0.265 s. Simulated against the measured step, it matches the rise and the final speed.

![Model validation](figures/model_validation.png)

The speed PI controller was designed on this model with the same pole-zero cancellation method:

- **Kp = 0.353, Ki = 1.333** (Ki/Kp = 1/τ, 8 rad/s bandwidth)
- **Deadband offset:** 55 added to the PI output
- **Output limits:** 0–255 PWM with clamping anti-windup

![Closed-loop Simulink model](figures/simulink_hw_pi.png)

---

## 5. Closed-loop results

The same controller runs on the Arduino every 20 ms, with two additions for the real hardware: a **kick-start** (a short PWM 150 burst to break static friction from rest) and a light low-pass filter on the speed reading.

| Step to 600 rad/s     | Simulation | Hardware                |
|-----------------------|------------|-------------------------|
| Time to 90% of target | 0.22 s     | **0.23 s**              |
| Overshoot             | ~1%        | within noise            |
| Steady-state speed    | 600 rad/s  | **600.2 rad/s** (±14.6) |
| Steady-state PWM      | 123        | **128**                 |

The hardware settles at a slightly higher PWM than the model predicts, meaning the real motor has a bit more friction. The integrator makes up for it, so the speed still lands on target.

**Note on the cascade:** the L293D can't measure current, so the hardware runs the outer speed loop only. The inner current loop is validated in simulation (Section 1).

---

## 6. Lessons learned

- **Actuator limits matter.** A controller can only do what the actuator allows; anti-windup was needed in both the simulation and the hardware.
- **Check the signal, not just the code.** Logging the encoder's analog voltage revealed alignment and rise-time problems that looked like software bugs.
- **Real motors aren't textbook motors.** Coulomb friction and the driver's PWM behavior made the physics model inaccurate, so identifying the model from measured data gave a much better match.

## Future work

- [ ] **Current sensing:** shunt resistor with an LM358 amplifier, to run the full cascade on hardware
- [ ] **CAN bus extension:** send speed commands between two Arduinos over CAN

---

## Project structure

```
MotorProject/
├── matlab/      motor_params.m, dc_motor_openloop.slx, dc_motor_pid.slx,
│                dc_motor_current_loop.slx, motor_params_hw.m,
│                dc_motor_hw_pi.slx, validate_model.m, compare_sim_hw.m
├── arduino/     motor_openloop_test, encoder_pulse_test, motor_rpm_test,
│                sensor_signal_test, motor_pi_control
├── data/        rpm_vs_pwm_6V.csv, step_0_to_150.csv, closed_loop_600.csv
├── 3d_models/   encoder_disk and encoder_holder (.f3d, .stl, .3mf)
├── figures/     plots, model screenshots and setup photos
├── Notes.md     engineering log
└── README.md
```

## How to run

**Textbook simulation**
1. In MATLAB, set the current folder to `matlab/`.
2. Run `motor_params.m`, then open `dc_motor_pid.slx` and click **Run**.

**Identified model and comparison**
1. Run `motor_params_hw.m`, then open `dc_motor_hw_pi.slx` and click **Run**.
2. Run `validate_model.m` to compare the model with the measured step.
3. Run `compare_sim_hw.m` to plot simulation vs. hardware.

**Hardware**
1. Upload `arduino/motor_pi_control/motor_pi_control.ino` to the Arduino Mega.
2. Open the Serial Monitor at 115200 baud (Newline).
3. Type a target speed in rad/s (for example, `600`) and press Enter. Type `0` to stop.