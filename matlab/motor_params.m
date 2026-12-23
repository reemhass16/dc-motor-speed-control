% DC motor parameters (typical small motor)
Ra = 1;      % armature resistance (ohm)
La = 0.5;    % armature inductance (H)
J  = 0.01;   % rotor inertia (kg*m^2)
B  = 0.1;    % viscous friction (N*m*s)
Kt = 0.01;   % torque constant (N*m/A)
Ke = 0.01;   % back-EMF constant (V*s/rad)
TL_0 = 0;    % load torque (N*m)

% Controller gains
Kp_i = 10;   Ki_i = 20;   % current PI
Kp_w = 4;    Ki_w = 40;   % speed PI (used in stage 3b)
V_max = 12;               % supply voltage limit (V)
I_max = 15;               % current limit (A)