#include "motor.h"
#include "pi.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { END = 4500, RELEASE = 1800, SUBSTEPS = 8 };

static void simulate(Motor motor, double load, double kaw, int trace)
{
    const Gains gains = {0.42, 6.4, kaw, 12.0, 0.001};
    State x = {0, 0};
    double integral = 0, iae = 0, peak = 0;
    int last_outside = RELEASE-1, clipped = 0;
    const char *name = kaw == 0 ? "PI" : "AW";
    for (int k = 0; k <= END; ++k) {
        double ref = k < 100 ? 0 : k < 1000 ? 120 : k < RELEASE ? 240 : 100;
        double torque = k < 600 ? 0 : load;
        double error = ref - x.speed;
        Command u = pi_step(gains, error, integral);
        if (!isfinite(x.current) || !isfinite(x.speed) || !isfinite(integral)) {
            fputs("Non-finite simulation state\n", stderr);
            exit(EXIT_FAILURE);
        }
        if (trace)
            printf("%s,%d,%.0f,%.6f,%.12g,%.12g,%.12g,%.12g\n", name, k,
                   ref, torque, x.speed, x.current, u.voltage, integral);

        if (k >= RELEASE) {
            if (fabs(error) > 2) last_outside = k;
            if (k < END) {
                iae += fabs(error) * gains.dt;
                if (fabs(u.voltage) == gains.limit) ++clipped;
                peak = fmax(peak, fabs(x.current));
            }
        }
        integral = u.next_integral;
        for (int s = 0; s < SUBSTEPS; ++s)
            x = advance(motor, x, u.voltage, torque, gains.dt/SUBSTEPS);
    }
    if (!trace) {
        /* Require at least 50 ms of in-band data before accepting recovery. */
        int recovery = last_outside + 1 <= END - 50 ?
                       last_outside + 1 - RELEASE : -1;
        printf("%s,%.4f,%.7f,%.4f,%d,%.8f,%d,%.6f\n", name,
               motor.resistance, motor.inertia, load, recovery, iae, clipped, peak);
    }
}

int main(int argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1],"trace") && strcmp(argv[1],"sweep"))) {
        fputs("Usage: motor trace|sweep\n", stderr);
        return EXIT_FAILURE;
    }
    int trace = !strcmp(argv[1],"trace");
    puts(trace ? "mode,ms,ref_rad_s,load_Nm,speed_rad_s,current_A,voltage_V,integral_V"
               : "mode,R_ohm,J_kg_m2,load_Nm,recovery_ms,iae_rad,clipped_ms,peak_A");
    const double factors[] = {0.8, 1, 1.2};
    const int low = trace ? 1 : 0, high = trace ? 1 : 2;
    for (int r = low; r <= high; ++r)
        for (int j = low; j <= high; ++j)
            for (int l = low; l <= high; ++l) {
                Motor m = {1.2*factors[r], 0.004, 0.06, 0.0004*factors[j], 0.0002};
                simulate(m, 0.1*factors[l], 0, trace);
                simulate(m, 0.1*factors[l], 50, trace);
            }
    return ferror(stdout) ? EXIT_FAILURE : EXIT_SUCCESS;
}
