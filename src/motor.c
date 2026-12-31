#include "motor.h"

static State rate(Motor m, State x, double u, double load)
{
    return (State){
        (u - m.resistance*x.current - m.constant*x.speed) / m.inductance,
        (m.constant*x.current - m.friction*x.speed - load) / m.inertia
    };
}

static State add(State x, State dx, double dt)
{
    return (State){x.current + dt*dx.current, x.speed + dt*dx.speed};
}

State advance(Motor m, State x, double voltage, double load, double h)
{
    State a = rate(m, x, voltage, load);
    State b = rate(m, add(x,a,h/2), voltage, load);
    State c = rate(m, add(x,b,h/2), voltage, load);
    State d = rate(m, add(x,c,h), voltage, load);
    State sum = {a.current + 2*b.current + 2*c.current + d.current,
                 a.speed + 2*b.speed + 2*c.speed + d.speed};
    return add(x, sum, h/6);
}
