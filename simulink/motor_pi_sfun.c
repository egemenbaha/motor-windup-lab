/* Simulation-only adapter. The delay block owns state so repeated calls to
 * mdlOutputs at the same time cannot advance the integral twice. */
#define S_FUNCTION_NAME motor_pi_sfun
#define S_FUNCTION_LEVEL 2
#include "simstruc.h"
#include "pi.h"

static void mdlInitializeSizes(SimStruct *S)
{
    ssSetNumSFcnParams(S, 0);
    if (!ssSetNumInputPorts(S, 3)) return;
    for (int p = 0; p < 3; ++p) {
        ssSetInputPortWidth(S, p, 1);
        ssSetInputPortDirectFeedThrough(S, p, 1);
        ssSetInputPortRequiredContiguous(S, p, 1);
    }
    if (!ssSetNumOutputPorts(S, 2)) return;
    ssSetOutputPortWidth(S, 0, 1);
    ssSetOutputPortWidth(S, 1, 1);
    ssSetNumSampleTimes(S, 1);
}

static void mdlInitializeSampleTimes(SimStruct *S)
{
    ssSetSampleTime(S, 0, 0.001);
    ssSetOffsetTime(S, 0, 0.0);
}

static void mdlOutputs(SimStruct *S, int_T tid)
{
    (void)tid;
    const double e = *ssGetInputPortRealSignal(S, 0);
    const double z = *ssGetInputPortRealSignal(S, 1);
    const double kaw = *ssGetInputPortRealSignal(S, 2);
    Gains gains = {0.42, 6.4, kaw, 12, 0.001};
    Command cmd = pi_step(gains, e, z);
    *ssGetOutputPortRealSignal(S, 0) = cmd.voltage;
    *ssGetOutputPortRealSignal(S, 1) = cmd.next_integral;
}

static void mdlTerminate(SimStruct *S) { (void)S; }
#include "simulink.c"
