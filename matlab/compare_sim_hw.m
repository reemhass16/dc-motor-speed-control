%% compare_sim_hw.m
% Compares the closed-loop speed step on the real motor against the
% simulation of the identified model with the same PI controller.
% Run from the matlab folder. Expects ../data/closed_loop_600.csv

motor_params_hw;

%% Read the Arduino log (time_ms,target,speed,pwm)
fname = fullfile('..', 'data', 'closed_loop_600.csv');
txt = fileread(fname);
L = strsplit(txt, {'\r\n', '\n'});
data = [];
for k = 1:numel(L)
    v = str2double(strsplit(strtrim(L{k}), ','));
    if numel(v) == 4 && all(~isnan(v))
        data(end+1, :) = v; %#ok<AGROW>
    end
end
k0 = find(data(:,1) == 21, 1, 'last');   % keep the last run after a reset
data = data(k0:end, :);

t_hw   = data(:,1)/1000;
ref_hw = data(:,2);
w_hw   = data(:,3);
u_hw   = data(:,4);
ts     = t_hw(find(ref_hw > 0, 1));      % time of the speed step
target = max(ref_hw);

%% Simulate the same step (identified model + PI with clamping anti-windup)
dt = 0.001;
tm = (0:dt:2.5)';
wm = zeros(size(tm)); um = zeros(size(tm));
integ = 0;
for k = 2:numel(tm)
    e = target - wm(k-1);
    u = pwm_offset + Kp_w*e + integ;
    if ~((u >= 255 && e > 0) || (u <= 0 && e < 0))
        integ = integ + Ki_w*e*dt;
    end
    u = min(max(pwm_offset + Kp_w*e + integ, 0), 255);
    um(k) = u;
    w_ss  = interp1(pwm_bp, w_tab, u, 'linear');
    wm(k) = wm(k-1) + dt*(w_ss - wm(k-1))/tau_m;
end

%% Plot speed and PWM
figure('Position', [100 100 800 600]);

subplot(2,1,1);
plot(t_hw - ts, w_hw, '.', 'MarkerSize', 8); hold on;
plot(tm, wm, 'LineWidth', 1.5);
yline(target, '--');
xlim([-0.2 2.5]); grid on;
ylabel('Speed (rad/s)');
legend('Hardware (encoder)', 'Simulation', 'Target', 'Location', 'southeast');
title(sprintf('Closed-Loop Speed Step to %d rad/s: Simulation vs. Hardware', target));

subplot(2,1,2);
stairs(t_hw - ts, u_hw, 'LineWidth', 1); hold on;
plot(tm, um, 'LineWidth', 1.5);
xlim([-0.2 2.5]); ylim([0 270]); grid on;
xlabel('Time after step (s)'); ylabel('PWM (0-255)');
legend('Hardware', 'Simulation', 'Location', 'northeast');
title('Controller Output');

saveas(gcf, fullfile('..', 'figures', 'sim_vs_hardware.png'));

%% Summary numbers
ss = (t_hw > ts + 1) & (ref_hw > 0);
fprintf('Hardware steady-state speed: %.1f rad/s (std %.1f)\n', mean(w_hw(ss)), std(w_hw(ss)));
fprintf('Hardware steady-state PWM:   %.1f   Simulation: %.1f\n', mean(u_hw(ss)), um(end));
fprintf('Time to 90%%: hardware %.2f s, simulation %.2f s\n', ...
    t_hw(find(w_hw >= 0.9*target & t_hw > ts, 1)) - ts, tm(find(wm >= 0.9*target, 1)));
