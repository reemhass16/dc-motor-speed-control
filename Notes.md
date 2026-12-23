\# Engineering Log – DC Motor Speed Control Project



Project goal: Design a speed controller for a small DC motor in MATLAB/Simulink, build it on real hardware, and check that the hardware behaves the way the simulation predicts.



Overview:



Modeled a DC motor in Simulink and designed a cascade PI controller (inner current loop, outer speed loop) using textbook parameters

Built the hardware: Arduino Mega, L293D motor driver, and an IR encoder with a 3D-printed disk and holder that I designed in Fusion 360

Measured the real motor (resistance, back-EMF constant, deadband, time constant) and identified a model from the data

Designed a speed PI controller on the identified model, ran it on the Arduino, and compared the hardware results to the simulation



\---



\## Phase 1: Simulation with a textbook motor model (Dec 18)



\### Open-loop motor model



\*\*Goal:\*\* Build a Simulink model of a DC motor from its electrical and mechanical equations.



\*\*Approach:\*\*

\- Wrote motor\_params.m with textbook motor parameters

\- Built the electrical loop (1/La, integrator, Ra feedback) and the mechanical

&#x20; loop (Kt, 1/J, integrator, B feedback), connected by back-EMF (Ke)

\- Applied a 12 V step and simulated for 5 s



!\[Open-loop motor model](figures/simulink\_open\_loop.png)



\*\*Results:\*\*

\- Speed settled at 1.2 rad/s, matching my hand calculation (ω = Kt·I/B)

\- Current rose smoothly to \~12 A (time constant La/Ra = 0.5 s)

\- I expected the current to spike and then drop, but it rose smoothly. With

&#x20; these parameters the back-EMF is tiny (Ke = 0.01), so it barely opposes

&#x20; the current.



\### Current loop



Before building the full cascade, I tested the inner current loop on its own

in a separate model (dc\_motor\_current\_loop.slx), so I didn't have to take the

main model apart.



!\[Current loop test model](figures/simulink\_current\_loop.png)



\- Current PI: Kp = 10, Ki = 20 (pole-zero cancellation, Ki/Kp = Ra/La)

\- A 1 A step settles in \~0.25 s with no overshoot



!\[Current loop step response](figures/current\_loop\_step.png)



\### Cascade speed loop



!\[Cascade speed controller](figures/simulink\_cascade.png)



\- Speed PI (Kp = 4, Ki = 40) feeding the current PI (Kp = 10, Ki = 20).

&#x20; The inner loop is 5× faster than the outer loop.

\- My first test at 1 rad/s failed: the voltage stuck at 12 V and the speed

&#x20; overshot to 1.2 rad/s. That was integrator windup, since 1 rad/s is too close

&#x20; to the motor's 1.2 rad/s top speed.

\- Fix: lowered the target to 0.5 rad/s and added clamping anti-windup

\- Result: 0.5 rad/s in \~0.7 s, \~1% overshoot, 5 A steady current



!\[Speed loop step response](figures/speed\_loop\_step.png)



\### Disturbance test



\- Added a load torque step (0.02 N·m at 1.5 s)

\- Speed dipped to \~0.38 rad/s and recovered to 0.5 rad/s by \~2.5 s

\- Current rose from 5 A to 7 A. The extra 2 A is exactly TL/Kt = 0.02/0.01,

&#x20; so the controller added just enough torque to cancel the load.



!\[Speed during load disturbance](figures/disturbance\_speed.png)



\---



\## Phase 2: Hardware setup (Dec 19)



\### Open-loop motor test



\*\*Goal:\*\* Drive the kit DC motor from the Arduino through an L293D driver and

control its speed with PWM (no feedback yet).



\*\*Setup:\*\*

\- Arduino Mega + L293D on a breadboard

\- D9 → EN1 (pin 1, PWM speed), D8 → IN1 (pin 2), D7 → IN2 (pin 7) for direction

\- Motor (kit DC motor, rated 3–6 V) on OUT1 (pin 3) and OUT2 (pin 6)

\- Two separate supplies with a shared ground: Arduino 5 V → pin 16 (chip

&#x20; logic), 6 V supply → pin 8 (motor power)

\- Arduino code: type a PWM value (0–255) in the Serial Monitor to set speed



\*\*What I learned:\*\*

\- The motor needs its own supply. USB is limited to \~500 mA, motors create

&#x20; electrical noise, and the L293D drops \~1.5 V. The 5 V and 6 V rails must

&#x20; never be connected; only the grounds are shared.

\- Serial bug: the leftover newline after a typed number was read as "0", which

&#x20; turned the motor back off. Fixed it by reading the whole line

&#x20; (readStringUntil) and ignoring empty lines.



\*\*Results:\*\*

\- Speed control works: lower PWM = slower motor

\- Stop threshold (deadband): \~50 PWM. Stutters on and off at 55 (stick-slip).

\- Start threshold from standstill: \~70 PWM, \~75 for a reliable start. The gap

&#x20; between starting and stopping is hysteresis from static friction being

&#x20; larger than kinetic friction.

\- Armature resistance: 8.6, 8.8, 8.6 Ω readings minus 0.8 Ω probe resistance

&#x20; → \*\*Ra ≈ 7.9 Ω\*\*, about 8× the textbook value I used in Simulink

\- Max stall current at 6 V ≈ (6 − 1.5)/7.9 ≈ 0.57 A, close to the L293D's

&#x20; \~0.6 A rating, so I avoid holding the motor stalled at full power



\### Photo-interrupter test



\- Wired the KY-010 photo-interrupter: S → pin 2 (interrupt), + → 5 V, − → GND

\- Wrote encoder\_pulse\_test to count rising edges with an interrupt

\- Passed a card through the slot 5 times and the count went up by exactly 5

\- Blocked = HIGH, open = LOW, so each disk tooth gives one pulse



\---



\## Phase 3: Encoder design and build (Dec 20–21)



\### Encoder disk



\*\*Measurements:\*\*

\- Motor body: \~24 mm long, \~12 mm across the flats, \~19 mm across the round sides

\- Shaft: front end, \~8 mm long, \~2 mm diameter

\- Sensor gap ≈ 1.9 mm.



\*\*Design (Fusion 360):\*\*

\- 30 mm diameter, 1.0 mm thick (\~0.45 mm clearance on each side of the gap)

\- 20 notches, 2.4 mm wide × 4 mm deep → 20 pulses per revolution

\- Hub: 6 mm diameter × 5 mm tall

\- Note: the circular pattern tool defaults to copying the whole body. Switching

&#x20; it to "Features" copies just the notch.



\*\*Printing:\*\*

\- I only had white PLA+, so I printed in white and planned to test whether it

&#x20; blocks the IR beam

\- Precision preset, 0.16 mm layers, 100% infill, 4 mm brim, \~5 min print

\- The 1.9 mm shaft hole came out too tight, so I later reprinted it at 2.1 mm



\### First RPM test and debugging the encoder



I wrote motor\_rpm\_test to count pulses every 100 ms and convert them to RPM

and rad/s. Holding the motor and sensor by hand, two problems showed up:

\- \~820 pulses per 100 ms with the motor \*\*off\*\* (fake counts)

\- Counts went \*\*down\*\* as the speed went up, to almost 0 at PWM 200–255



To see what was going on, I wired the sensor signal to A0 as well and logged

the actual voltage (sensor\_signal\_test):

\- At speed, the "blocked" peak dropped from \~780 at PWM 100 to \~450 at PWM 255.

&#x20; The Arduino needs \~3.0 V (≈615) to read HIGH, so fast teeth were being missed.

\- A tooth resting in the slot read \~610, right at the HIGH threshold, so noise

&#x20; flipped it back and forth. That was the source of the fake counts.

\- Dime test: a dime fully in the slot read \~900–970, so the sensor itself was

&#x20; fine. The disk just wasn't covering the beam fully.

\- The slot is only \~2 mm deep with the beam \~1 mm down, so the disk edge can

&#x20; only dip \~1.5 mm in. There was no way to hold that by hand.



\*\*Decision:\*\* design a holder that fixes the motor height and sensor position.



\### Encoder holder



\*\*Design (Fusion 360, all mm):\*\*

\- Base 55 × 40 × 3

\- Motor cradle 22 × 28, 29 tall, with a 19.4 wide × 8.5 deep channel. The motor

&#x20; lies on its flat side, putting the shaft 29.5 above the bottom.

\- Sensor pedestal 22 × 26 × 6, with a 1 mm gap from the cradle

\- I set the disk edge to sit \~1 mm into the slot on purpose, so I could shim

&#x20; the sensor up with paper if needed

\- I drew the channel rectangle 40 mm long so it overhangs both ends of the

&#x20; cradle; the cut only removes material where it overlaps the block

\- Checked it with Inspect → Measure: channel floor 19.4 × 22 (426.8 mm²),

&#x20; wall tops 4.3 × 22 (94.6 mm²), depth 8.5 mm, all matching the design



\*\*Printing:\*\* Normal preset, 0.2 mm layers, 20% infill, no supports, \~40 min.

The motor fits snugly in the channel.



!\[Encoder holder close-up](figures/setup\_closeup.jpg)



\### Pull-up resistor



With the holder, a resting tooth read \~775–815, safely above the threshold.

At speed, though, the peaks were \~730–880 at PWM 100 but only \~580–680 at

PWM 255, so some teeth were still missed at high speed.



\*\*Cause:\*\* the KY-010's built-in 10 kΩ pull-up is too weak, so the signal

rises too slowly between teeth.



\*\*Fix:\*\* added a pull-up resistor from the signal to the Arduino 5 V rail:

\- 2.2 kΩ was too strong: peaks reached \~1000, but the low side only dropped to

&#x20; \~740, so the signal never read LOW

\- \*\*10 kΩ works:\*\* low \~330, high \~900 at every speed.

\---



\## Phase 4: Measuring the real motor (Dec 22)



\### RPM vs. PWM (6 V supply)



\- 0 pulses at rest, so the fake counts are gone

\- PWM 100 ≈ 5,200 RPM, 150 ≈ 9,000, 200 ≈ 11,100, 255 ≈ 13,200 RPM

\- Later runs settled around \~11,300 RPM (1,185 rad/s) at PWM 255



\### Back-EMF and torque constants



\- Current with the multimeter in series: \~53 mA at PWM 255. The meter's

&#x20; internal resistance slowed the motor to \~10,000 RPM while it was in the circuit.

\- Voltage across the motor: 3.92 V and 3.83 V. The motor slowed audibly

&#x20; whenever the probes touched it, so I paired each voltage with the speed read

&#x20; at the same moment.

\- PWM makes the readings jump around, so I used PWM 255 (fully on) for the

&#x20; cleanest DC readings

\- \*\*Ke = Kt ≈ 0.0036 V·s/rad\*\*, from Ke = (V − I·Ra)/ω (average of two readings)

\- Friction torque ≈ 1.9 × 10⁻⁴ N·m at full speed



\### Deadband



\- Stops when lowered to \*\*55\*\*

\- Starts from rest anywhere from \*\*70 to 120\*\*, depending on where the rotor

&#x20; stopped. The motor has "sticky" positions from the magnets and brushes.



\### Step response (PWM 0 → 150, sampled every 20 ms)



\- Steady speed ≈ 828 rad/s (\~7,900 RPM)

\- \*\*Time constant τ ≈ 0.265 s\*\* (63% at 0.27 s, 90% at 0.59 s)

\- The coast-down after PWM 0 was nearly a straight line (\~0.42 s to stop),

&#x20; which means the friction is mostly constant (Coulomb) friction rather than

&#x20; viscous (B·ω)



\*\*Takeaway:\*\* the textbook equations with my measured Ra and Ke don't fully

capture this motor, because of the Coulomb friction and because the L293D lets

the motor coast during each PWM off-pulse. So I identified the model directly

from the measured data instead.



\---



\## Phase 5: Model identification and controller design



\### Identified model



motor\_params\_hw.m holds a static map from PWM to steady speed (0–55 → 0,

120 → 575, 150 → 828, 255 → 1,185 rad/s) followed by a first-order lag with

τ = 0.265 s. Simulating the 0 → 150 step on top of the measured data showed

the model matches the rise and the final speed.



!\[Model validation](figures/model\_validation.png)



\### Speed PI controller



\- Same pole-zero cancellation method as in Phase 1: Ki/Kp = 1/τ, 8 rad/s

&#x20; bandwidth, local gain \~6 rad/s per PWM → \*\*Kp = 0.353, Ki = 1.333\*\*

\- PWM offset of 55 added to the PI output to compensate for the deadband

\- Output limited to 0–255 with clamping anti-windup



!\[Closed-loop model with the identified motor](figures/simulink\_hw\_pi.png)



\- Step to 600 rad/s: 90% in \~0.22 s, \~1% overshoot, no steady-state error

\- PWM hits 255 briefly, then settles at \~123



!\[Simulated closed-loop speed](figures/hw\_pi\_speed.png)



\---



\## Phase 6: Closed-loop control on hardware



\*\*Code (motor\_pi\_control.ino):\*\*

\- Same Kp, Ki, offset and anti-windup as Simulink, updated every 20 ms

\- Kick-start: a PWM 150 burst if the motor is stopped, to break static friction

\- Light low-pass filter on the speed reading to smooth out counting noise

\- Type a target speed in rad/s in the Serial Monitor



\*\*Results (step to 600 rad/s):\*\*

\- 90% of target in \*\*0.23 s\*\* (simulation: 0.22 s)

\- Average speed once settled: \*\*600.2 rad/s\*\*, ±14.6 rad/s (about ±2.4%,

&#x20; mostly encoder counting noise)

\- Settled PWM: \*\*128\*\* (simulation: 123). The real motor has slightly more

&#x20; friction than the model, and the integrator makes up for it.

\- Coasted to a stop in \~0.6 s after I typed 0



!\[Simulation vs. hardware](figures/sim\_vs\_hardware.png)



\*\*Final setup:\*\*



!\[Final hardware setup](figures/setup\_top.jpg)

