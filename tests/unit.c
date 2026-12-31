#include "pi.h"
#include "motor.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void near(double x, double expected)
{
    assert(fabs(x - expected) < 1e-10);
}

int main(void)
{
    Gains g = {0.42, 6.4, 50, 12, 0.001};
    Command small = pi_step(g, 2, 1);
    near(small.voltage, 1.84);
    near(small.next_integral, 1.0128);
    for (int s = -1; s <= 1; s += 2) {
        Command sat = pi_step(g, s*100, 0);
        near(sat.voltage, s*12);
        near(sat.next_integral, -s*0.86);
    }
    g.kaw = 0;
    near(pi_step(g, 100, 0).next_integral, 0.64);
    Motor m = {1.2, 0.004, 0.06, 0.0004, 0.0002};
    /* At 100 rad/s and 0.1 Nm, the required drive is 8.4 V. */
    State eq = advance(m, (State){2, 100}, 8.4, 0.1, 0.001);
    near(eq.current, 2);
    near(eq.speed, 100);
    /* Recover the analytic RL response with electromechanical coupling off. */
    m.constant = 0;
    State x = {0, 0};
    for (int n = 0; n < 1000; ++n) x = advance(m, x, 12, 0, 1e-5);
    near(x.current, 10*(1-exp(-3)));
    near(x.speed, 0);
    puts("PASS: PI update, symmetric clipping, equilibrium and RL transient");
    return 0;
}
