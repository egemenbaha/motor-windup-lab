#include "pi.h"

Command pi_step(Gains g, double error, double integral)
{
    const double raw = g.kp * error + integral;
    const double applied = raw > g.limit ? g.limit :
                          (raw < -g.limit ? -g.limit : raw);
    /* Back-calculation tracks the actuator only when clipping occurs. */
    const double rate = g.ki * error + g.kaw * (applied - raw);
    return (Command){applied, integral + g.dt * rate};
}
