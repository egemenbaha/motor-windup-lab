# Motor Windup Lab

**How much braking current does a faster recovery cost?** A simulated DC motor runs out of voltage while tracking an impossible speed command. Once the command drops, two PI controllers face the same motor, load and voltage limit. Only the anti-windup gain changes.

![Simulated rotor speed and armature current following the command reduction](results/recovery.svg)

## What happened

At 1.8 s the command drops from 240 to 100 rad/s. The plain PI controller keeps applying positive voltage while its integral unwinds. Back-calculation allows immediate braking and a brief undershoot. The table reports the nominal **C simulation** from that instant onward.

| Metric after the command drops | Plain PI | PI with back-calculation |
| --- | ---: | ---: |
| Time to settle within ±2 rad/s | 1,403 ms | 208 ms |
| Integrated absolute speed error | 71.75 rad | 3.03 rad |
| Time at either voltage rail | 1,201 ms | 18 ms |
| Peak absolute armature current | 2.19 A | 16.41 A |

The faster controller demands about **7.5 times the peak current** in this window. A voltage clamp alone does not bound current at a motor's rated value. A useful next experiment would add a current-limited inner loop and repeat the same test.

All [27 paired parameter combinations](results/sweep.csv) gave faster recovery and higher peak absolute current with back-calculation. The sweep independently scales resistance, inertia and load torque by 0.8, 1.0 and 1.2. These are deterministic simulation cases with illustrative parameters. No hardware measurements or motor ratings are assumed.

## Reproduce the experiment

From the repository root, use a C11 compiler, Make and Python 3.9+ with its standard library.

```sh
make test      # compile, simulate and check both controllers
make report    # also regenerate results/sweep.csv and results/recovery.svg
```

The [C controller](src/pi.c) takes an error and integral state and returns a voltage and next state. The [plant](src/motor.c) uses eight RK4 substeps per millisecond. Run `./build/motor trace` for the nominal traces or `./build/motor sweep` for the full metrics table. Both write CSV to standard output.

## Run in Simulink

From MATLAB at the repository root, run the following to generate an editable block diagram. The first model needs only MATLAB and Simulink.

```matlab
addpath('simulink')
mdl = build_motor(false);
open_system(mdl)
open_system([mdl '/Speed scope'])
sim(mdl);
```

Set the **Kaw** constant to 0 for plain PI or 50 for back-calculation. The default is 50. Save edits under a different name before rebuilding. The generator writes to `build/`.

To check both implementations, first run `make data` from a shell at the repository root. Close the generated models, configure a supported C compiler with `mex -setup C` if needed, then run in MATLAB.

```matlab
addpath('simulink')
verify_motor(true)
```

- **MotorWindup.slx** implements the PI equations with native blocks. Run `verify_motor(false)` to check just this variant without MEX.
- **MotorWindupC.slx** calls the same C function as the standalone executable via a [Level-2 C MEX S-function](simulink/motor_pi_sfun.c). Rebuild this variant locally to compile the adapter for your platform.
- Both models use a discrete state-space plant computed by matrix exponential. The [comparison](simulink/verify_motor.m) checks 4,501 time stamps per controller and five signals against the C traces. The absolute tolerance is 1e-5 in each signal's units.

[GitHub Actions](https://github.com/egemenbaha/motor-windup-lab/actions/workflows/verify.yml) runs the native tests and uploads the CSV files. On public runs the Simulink job also builds the models and checks the traces. Check the individual job status before interpreting the simulation results. A generated model alone does not establish a passing comparison.

## Lab guide

Read the [equations, gain selection and measurement rules](docs/experiment.md). Try predicting which controller will reverse the drive voltage at 1.8 s, then compare the `integral_V` and `voltage_V` columns in `build/trace.csv`.
