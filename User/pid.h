#ifndef __PID_H
#define __PID_H

/* 外环：角度 PD */
typedef struct {
    float kp;
    float kd;
    float prev_error;
} PD_t;

/* 内环：速度 PI */
typedef struct {
    float kp;
    float ki;
    float integral;
    float integral_max;
} PI_t;

float PD_Compute(PD_t *pd, float error, float dt);
float PI_Compute(PI_t *pi, float error, float dt);

#endif
