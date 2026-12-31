function model = build_motor(useC)
%BUILD_MOTOR Create a standalone block model or a C MEX variant in build/.
if nargin == 0, useC = false; end
here = fileparts(mfilename('fullpath'));
root = fileparts(here);
out = fullfile(root,'build');
if ~isfolder(out), mkdir(out); end
addpath(out);
model = 'MotorWindup';
if useC, model = 'MotorWindupC'; end
assert(~bdIsLoaded(model),'Close %s before rebuilding it.',model);
if useC
    clear motor_pi_sfun
    mex(['-I' fullfile(root,'src')],'-outdir',out, ...
        fullfile(here,'motor_pi_sfun.c'),fullfile(root,'src','pi.c'));
end
load_system('simulink');
new_system(model);
set_param(model,'SolverType','Fixed-step','Solver','FixedStepDiscrete', ...
    'FixedStep','0.001','StopTime','4.5','ReturnWorkspaceOutputs','on');

% Exact ZOH discretization. Inputs = [voltage; load], states = [i; omega].
R = 1.2; L = 0.004; K = 0.06; J = 4e-4; b = 2e-4;
A = [-R/L -K/L; K/J -b/J];
B = [1/L 0; 0 -1/J];
E = expm([A B; zeros(2,4)]*0.001);
step('Start',40,45,'0.1','120');
step('Overload',40,115,'1','120');
step('Release',40,185,'1.8','-140');
step('Load torque',665,30,'0.6','0.1');
block('Math Operations/Sum','Reference',[150 93 180 167],'Inputs','+++','IconShape','rectangular');
block('Math Operations/Sum','Error',[235 115 265 145],'Inputs','+-');
block('Sources/Constant','Kaw',[280 375 330 405],'Value','50','SampleTime','0.001');
block('Discrete/Unit Delay','Integral',[500 285 550 325], ...
    'SampleTime','0.001','InitialCondition','0','Orientation','left');
wire('Start/1','Reference/1'); wire('Overload/1','Reference/2');
wire('Release/1','Reference/3'); wire('Reference/1','Error/1');
if useC
    block('User-Defined Functions/S-Function','C PI',[398 106 538 244], ...
        'FunctionName','motor_pi_sfun');
    wire('Error/1','C PI/1'); wire('Integral/1','C PI/2');
    wire('Kaw/1','C PI/3'); wire('C PI/2','Integral/1');
    drive = 'C PI/1';
else
    block('Math Operations/Gain','Kp',[325 110 385 150],'Gain','0.42');
    block('Math Operations/Sum','Raw',[440 115 470 145],'Inputs','++');
    block('Discontinuities/Saturation','Voltage limit',[530 110 600 150], ...
        'UpperLimit','12','LowerLimit','-12');
    block('Math Operations/Sum','Tracking error',[540 195 570 225], ...
        'Inputs','+-','Orientation','left','IconShape','rectangular');
    block('Math Operations/Product','Correction',[415 195 455 235],'Orientation','left');
    block('Math Operations/Gain','Ki',[296 258 348 292],'Gain','6.4');
    block('Math Operations/Sum','Rate',[375 260 405 290],'Inputs','++');
    block('Math Operations/Gain','Ts',[425 258 470 292],'Gain','0.001');
    block('Math Operations/Sum','Next state',[612 260 642 290],'Inputs','++');
    wire('Error/1','Kp/1'); wire('Kp/1','Raw/1'); wire('Integral/1','Raw/2');
    wire('Raw/1','Voltage limit/1'); wire('Voltage limit/1','Tracking error/1');
    wire('Raw/1','Tracking error/2'); wire('Tracking error/1','Correction/1');
    wire('Kaw/1','Correction/2'); wire('Error/1','Ki/1'); wire('Ki/1','Rate/1');
    wire('Correction/1','Rate/2'); wire('Rate/1','Ts/1'); wire('Ts/1','Next state/1');
    wire('Integral/1','Next state/2'); wire('Next state/1','Integral/1');
    drive = 'Voltage limit/1';
end
block('Signal Routing/Mux','Inputs',[755 120 760 170],'Inputs','2');
block('Discrete/Discrete State-Space','DC motor',[810 110 960 180], ...
    'A',mat2str(E(1:2,1:2),17),'B',mat2str(E(1:2,3:4),17), ...
    'C','eye(2)','D','zeros(2,2)','SampleTime','0.001');
block('Signal Routing/Demux','States',[1005 120 1010 170],'Outputs','2');
block('Signal Routing/Mux','Signals',[1105 95 1110 295],'Inputs','5');
block('Sinks/To Workspace','Trace',[1170 176 1290 214], ...
    'VariableName','signalsOut','SaveFormat','Timeseries','MaxDataPoints','inf');
block('Sinks/Scope','Speed scope',[1170 30 1230 80],'NumInputPorts','2');
wire(drive,'Inputs/1'); wire('Load torque/1','Inputs/2');
wire('Inputs/1','DC motor/1'); wire('DC motor/1','States/1');
wire('States/2','Error/2'); wire('Reference/1','Signals/1');
wire('States/2','Signals/2'); wire('States/1','Signals/3');
wire(drive,'Signals/4'); wire('Integral/1','Signals/5');
wire('Signals/1','Trace/1'); wire('Reference/1','Speed scope/1');
wire('States/2','Speed scope/2');
set_param(model,'SimulationCommand','update');
save_system(model,fullfile(out,[model '.slx']));

    function block(lib,name,pos,varargin)
        add_block(['simulink/' lib],[model '/' name],'Position',pos,varargin{:});
    end
    function step(name,x,y,t,value)
        block('Sources/Step',name,[x y x+50 y+32], ...
            'Time',t,'Before','0','After',value,'SampleTime','0.001');
    end
    function wire(src,dst)
        add_line(model,src,dst,'autorouting','on');
    end
end
