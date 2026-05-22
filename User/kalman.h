#ifndef __KALMAN_H
#define __KALMAN_H

typedef struct {
    float angle;  /* 当前角度估计 */
    float P;      /* 误差协方差 */
    float Q;      /* 过程噪声（陀螺漂移） */
    float R;      /* 量测噪声（加速度计） */
} Kalman1D_t;

void Kalman1D_update(Kalman1D_t *kf, float accel_angle, float gyro_rate, float dt);

#endif
