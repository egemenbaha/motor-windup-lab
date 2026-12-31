# DC motor control under voltage saturation

## 1. Couple the circuit to the rotor

With positive load torque opposing positive rotation, Kirchhoff's voltage law and angular momentum balance give

$$
L \\dot i = u - R i - K\\omega, \\qquad
J \\dot\\omega = K i - b\\omega - \\tau_L .
$$

The motor constant has the same numerical value for torque and back EMF in SI units. The two cross terms cancel when forming the stored energy rate. This provides a sign check.

$$
\\frac{d}{dt}\\left(\\tfrac12 Li^2+\\tfrac12 J\\omega^2\\right)
= ui - Ri^2 - b\\omega^2 - \\tau_L\\omega .
$$

| Quantity | Value |
| --- | ---: |
| Armature resistance R | 1.2 Ω |
| Inductance L | 4 mH |
| Torque and back EMF constant K | 0.06 N·m/A, 0.06 V·s/rad |
| Rotor inertia J | 0.0004 kg·m² |
| Viscous friction b | 0.0002 N·m·s/rad |
| Signed drive voltage | −12 to +12 V |
| Sampling interval | 1 ms |

At steady state the maximum positive speed is

$$
\\omega_{max}=\\frac{K U_{max}-R\\tau_L}{Rb+K^2}.
$$

With 0.10 N·m load, this gives 156.25 rad/s. A target of 240 rad/s would need 17.36 V. Holding 100 rad/s needs just 2 A and 8.4 V. The test deliberately crosses the actuator boundary.

## 2. Choose a baseline and isolate the change

For a starting estimate, neglect the fast electrical pole (L/R ≈ 3.33 ms). The reduced plant from voltage to speed is G(s) = g/(s+a), with g = K/(RJ) = 125 and a = (b+K²/R)/J = 8 in SI units. A continuous PI yields the characteristic polynomial

$$
s^2+(a+gK_p)s+gK_i .
$$

Choosing Kp = 0.42 and Ki = 6.4 gives a natural frequency near 28.3 rad/s and damping ratio near 1.07 in this approximation. The experiment retains inductance, sampling and voltage clipping. These gains serve as a reproducible baseline, with no optimality claim.

At sample k measure the speed, compute the command, and then update the integral state in volts.

$$
e_k=r_k-\\omega_k,\\qquad v_k=K_p e_k+z_k,\\qquad u_k=\\mathrm{clip}(v_k,-12,12)
$$

$$
z_{k+1}=z_k+T_s[K_i e_k+K_{aw}(u_k-v_k)] .
$$

Both cases begin at rest with zero integral. With Kaw = 0 the integrator continues to accumulate error throughout saturation. With Kaw = 50 per second, the correction has a 20 ms tracking time constant. It disappears when the voltage is achievable. During rapid braking the applied voltage can be negative while the back EMF is still positive, driving a large negative current.

## 3. Run the timeline

| Time | Change | Purpose |
| ---: | --- | --- |
| 0.10 s | Reference rises to 120 rad/s | Observe initial acceleration |
| 0.60 s | Opposing load rises to 0.10 N·m | Test disturbance rejection |
| 1.00 s | Reference rises to 240 rad/s | Sustain voltage saturation |
| 1.80 s | Reference drops to 100 rad/s | Start recovery measurements |
| 4.50 s | End of observation | Verify final equilibrium |

At each sample the controller sees the current plant state. Hold the resulting voltage and the load constant until the next sample. The C integrator uses RK4 with a 125 µs step. Simulink obtains the discrete matrices from the top two rows of the exponential of the augmented continuous system. A separate [standard-library check](../tests/reference.py) computes that transition by scaling, Taylor expansion and squaring.

## 4. Interpret the measurements

- **Recovery time** starts at 1.80 s and ends at the first sample after the last excursion outside 98–102 rad/s. Require at least 50 ms of remaining in-band observation. A value of −1 indicates insufficient settling evidence.
- **IAE** sums absolute speed error times 1 ms over [1.80, 4.50) s. It penalizes both persistence and magnitude.
- **Clipping duration** counts 1 ms intervals at either voltage rail in that same window.
- **Peak current** is the largest absolute current sampled at 1 kHz in that window. Faster peaks between samples may be missed.

The ideal drive permits both voltage polarities and instantaneous switching. Current protection, PWM ripple, temperature drift, sensor noise and mechanical backlash are absent. The two controllers can agree with their mathematical models while both depart from a physical bench. The 27 cases vary parameters independently on a fixed grid and provide no probabilistic guarantee.
