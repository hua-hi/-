#include "kalman.h"

/* 1D 卡尔曼滤波更新：融合加速度计角度（量测）与陀螺仪积分（预测） */
void Kalman1D_update(Kalman1D_t *kf, float accel_angle, float gyro_rate, float dt)
{
    /* 预测步骤 */
    kf->angle += gyro_rate * dt;
    kf->P     += kf->Q;

    /* 更新步骤 */
    float K    = kf->P / (kf->P + kf->R);
    kf->angle += K * (accel_angle - kf->angle);
    kf->P      = (1.0f - K) * kf->P;
}
