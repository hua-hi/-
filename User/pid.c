#include "pid.h"

float PD_Compute(PD_t *pd, float error, float dt)
{
    float output = pd->kp * error + pd->kd * (error - pd->prev_error) / dt;
    pd->prev_error = error;
    if (output >  1000.0f) output =  1000.0f;
    if (output < -1000.0f) output = -1000.0f;
    return output;
}

float PI_Compute(PI_t *pi, float error, float dt)
{
    pi->integral += error * dt;
    if (pi->integral >  pi->integral_max) pi->integral =  pi->integral_max;
    if (pi->integral < -pi->integral_max) pi->integral = -pi->integral_max;
    float output = pi->kp * error + pi->ki * pi->integral;
    if (output >  1000.0f) output =  1000.0f;
    if (output < -1000.0f) output = -1000.0f;
    return output;
}
