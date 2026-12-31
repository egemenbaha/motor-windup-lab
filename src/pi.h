#ifndef MOTOR_PI_H
#define MOTOR_PI_H

typedef struct {
    double kp, ki, kaw, limit, dt;
} Gains;

typedef struct {
    double voltage, next_integral;
} Command;

/* Integral state is in volts. Gains and sample interval are positive
   except kaw, which is zero for the unprotected baseline. */
Command pi_step(Gains gains, double error, double integral);

#endif
