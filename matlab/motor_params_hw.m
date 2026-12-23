%% motor_params_hw.m
% Identified model of the real motor hardware
% Setup: 6.0 V supply, L293D driver (enable-pin PWM), 20-slot encoder,
%        10 kOhm pull-up on the encoder signal (keep it in the circuit)

%% Measured electrical constants (for reference)
Ra = 7.9;          % armature resistance (ohm), multimeter
Ke = 0.0036;       % back-EMF constant (V*s/rad), voltage + speed test
Kt = Ke;           % torque constant (N*m/A), equal to Ke in SI units

%% Identified PWM -> speed model
% Static map: steady-state speed at each PWM (measured with the encoder)
% followed by a first-order lag with the measured time constant.
pwm_bp = [0   55   120   150   255];   % PWM breakpoints
w_tab  = [0    0   575   828  1185];   % steady-state speed (rad/s)
tau_m  = 0.265;                         % time constant from 0->150 step (s)

%% Deadband
pwm_stop  = 55;    % motor stops below this while running
pwm_start = 70;    % lowest PWM that starts it from rest (can be up to ~120)
pwm_offset = pwm_stop;   % added to the PI output so it works above the deadband

%% Speed PI controller (pole-zero cancellation, same method as before)
K_lin = 6;                    % local gain near the operating range (rad/s per PWM)
wc    = 8;                    % desired closed-loop bandwidth (rad/s)
Kp_w  = wc*tau_m/K_lin;       % proportional gain (PWM per rad/s)  ~0.35
Ki_w  = Kp_w/tau_m;           % integral gain                      ~1.33

%% Test input
w_ref  = 600;      % speed target (rad/s), about 5,700 RPM
t_step = 0.5;      % time of the speed step (s)
