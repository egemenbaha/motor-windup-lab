function verify_motor(withMex)
%VERIFY_MOTOR Compare independent Simulink and C trajectories, sample by sample.
if nargin == 0, withMex = true; end
root = fileparts(fileparts(mfilename('fullpath')));
file = fullfile(root,'build','trace.csv');
assert(isfile(file),'Run make data at the repository root first.');
T = readtable(file,'TextType','string');
for useC = 0:double(withMex)
    model = build_motor(useC);
    cleanup = onCleanup(@() close_system(model,0));
    for kaw = [0 50]
        mode = "PI";
        if kaw > 0, mode = "AW"; end
        subset = T(T.mode == mode,:);
        expected = subset{:,{'ref_rad_s','speed_rad_s','current_A','voltage_V','integral_V'}};
        input = Simulink.SimulationInput(model);
        input = input.setBlockParameter([model '/Kaw'],'Value',num2str(kaw));
        out = sim(input);
        log = out.signalsOut;
        assert(isequal(size(log.Data),[4501 5]),'Unexpected log shape.');
        assert(max(abs(log.Time(:) - subset.ms/1000)) < 1e-10,'Time grid mismatch.');
        delta = max(abs(log.Data - expected),[],1);
        fprintf('%s %s | max abs [ref speed current voltage integral] %s\n', ...
            model,char(mode),mat2str(delta,5));
        assert(all(isfinite(log.Data),'all') && all(delta < 1e-5), ...
            'C and Simulink traces disagree.');
    end
    clear cleanup
end
end
