%% validate_model.m
% Compares the identified motor model against the measured 0 -> 150 PWM step.
% Run from the matlab folder. Expects ../data/step_0_to_150.csv

motor_params_hw;

%% Read the Arduino log (skips text lines and partial lines)
fname = fullfile('..', 'data', 'step_0_to_150.csv');
txt = fileread(fname);
L = strsplit(txt, {'\r\n', '\n'});
data = [];
for k = 1:numel(L)
    v = str2double(strsplit(strtrim(L{k}), ','));
    if numel(v) == 5 && all(~isnan(v))
        data(end+1, :) = v; %#ok<AGROW>
    end
end
k0 = find(data(:,1) == 20, 1, 'last');   % keep the last run after a reset
data = data(k0:end, :);

t   = data(:,1)/1000;    % s
pwm = data(:,2);
w   = data(:,5);         % rad/s

%% Simulate the model with the same PWM input
dt = 0.001;
tm = (t(1):dt:t(end))';
u  = interp1(t, pwm, tm, 'previous', 0);
wm = zeros(size(tm));
for k = 2:numel(tm)
    w_ss  = interp1(pwm_bp, w_tab, u(k-1), 'linear');
    wm(k) = wm(k-1) + dt*(w_ss - wm(k-1))/tau_m;
end

%% Plot
ts = t(find(pwm > 0, 1));
figure;
plot(t - ts, w, '.', 'MarkerSize', 8); hold on;
plot(tm - ts, wm, 'LineWidth', 1.5);
xlim([-0.2 2]); grid on;
xlabel('Time after step (s)'); ylabel('Speed (rad/s)');
legend('Measured (encoder)', 'Model', 'Location', 'southeast');
title('Open-loop step, PWM 0 \rightarrow 150');
saveas(gcf, fullfile('..', 'figures', 'model_validation.png'));
