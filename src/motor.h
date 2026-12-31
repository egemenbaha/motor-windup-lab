#ifndef MOTOR_H
#define MOTOR_H

typedef struct {
    double resistance, inductance, constant, inertia, friction;
} Motor;

typedef struct {
    double current, speed;
} State;

/* One RK4 integration step with voltage and load held constant. */
State advance(Motor m, State x, double voltage, double load, double h);

#endif
