/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2023/12/26
 * Description        : Main program body.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

#include "debug.h"
#include "oled.h"
#include "mpu6050.h"
#include "kalman.h"
#include "bluetooth.h"
#include "motor.h"
#include <math.h>

/* 角度格式化显示：整行一次性写入，避免分段写导致的闪屏
 * 格式：label(2) + sign(1) + 整数3位 + '.' + 小数1位 = 8字符
 * 例：P:+015.3
 */
static void show_angle(uint8_t x, uint8_t page, const char *label, float angle)
{
    int32_t  val    = (int32_t)(angle * 10.0f); /* ×10保留一位小数 */
    uint32_t absval = (val < 0) ? (uint32_t)(-val) : (uint32_t)val;
    char buf[9];
    buf[0] = label[0];
    buf[1] = label[1];
    buf[2] = (val < 0) ? '-' : '+';
    buf[3] = '0' + (absval / 100 / 10 % 10); /* 百位 */
    buf[4] = '0' + (absval / 100 % 10);       /* 十位 */
    buf[5] = '0' + (absval / 10 % 10);        /* 个位 */
    buf[6] = '.';
    buf[7] = '0' + (absval % 10);             /* 小数位 */
    buf[8] = '\0';
    OLED_ShowString(x, page, buf);
}

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(115200);
    printf("SystemClk:%d\r\n", SystemCoreClock);
    printf("ChipID:%08x\r\n", DBGMCU_GetCHIPID());

    OLED_Init();

    if (MPU6050_Init() != 0) {
        OLED_ShowString(0, 2, "MPU ERR!");
        while(1);
    }

    BT_Init();
    Motor_Init();

    /* 卡尔曼滤波器初始化：Q=0.001 R=0.1 P=1.0 */
    Kalman1D_t pitch_kf = {0, 1.0f, 0.001f, 0.1f};
    Kalman1D_t roll_kf  = {0, 1.0f, 0.001f, 0.1f};

    MPU6050_Data_t mpu;

    while(1)
    {
        MPU6050_Read(&mpu);

        /* 归一化加速度（±2g，LSB=16384） */
        float ax = mpu.acc_x / 16384.0f;
        float ay = mpu.acc_y / 16384.0f;
        float az = mpu.acc_z / 16384.0f;

        /* 归一化陀螺仪（±250°/s，LSB=131） */
        float gx = mpu.gyro_x / 131.0f;
        float gy = mpu.gyro_y / 131.0f;

        /* 加速度计角度计算 */
        float accel_pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 57.2957795f;
        float accel_roll  = atan2f(ay, az) * 57.2957795f;

        /* 卡尔曼融合，dt=10ms */
        Kalman1D_update(&pitch_kf, accel_pitch, gx, 0.01f);
        Kalman1D_update(&roll_kf,  accel_roll,  gy, 0.01f);

        /* 超时检测：50次×10ms=500ms无指令→停止 */
        if (bt_timeout_cnt < 0xFFFF) bt_timeout_cnt++;
        if (bt_timeout_cnt >= 50) bt_cmd = BT_CMD_STOP;

        /* 蓝牙指令控制电机（固定速度500测试） */
        switch (bt_cmd) {
            case BT_CMD_FORWARD:  Motor_SetSpeed( 500,  500); break;
            case BT_CMD_BACKWARD: Motor_SetSpeed(-500, -500); break;
            default:              Motor_SetSpeed(   0,    0); break;
        }

        /* 每100ms刷新OLED+发送蓝牙（降低刷新率消除闪屏） */
        static uint8_t refresh_cnt = 0;
        if (++refresh_cnt >= 10) {
            refresh_cnt = 0;
            show_angle(0, 0, "P:", pitch_kf.angle);
            show_angle(0, 2, "R:", roll_kf.angle);
            char cmd_str[7] = "CMD: ";
            cmd_str[4] = (char)bt_cmd;
            OLED_ShowString(0, 4, cmd_str);
            BT_SendAngle(pitch_kf.angle);
            /* 串口波形暂时关闭，调试蓝牙 */
            // int32_t k = (int32_t)(pitch_kf.angle * 100.0f);
            // int32_t a = (int32_t)(accel_pitch    * 100.0f);
            // printf("{plotter}%c%d.%02d,%c%d.%02d\r\n",
            //        k < 0 ? '-' : '+', (k < 0 ? -k : k) / 100, (k < 0 ? -k : k) % 100,
            //        a < 0 ? '-' : '+', (a < 0 ? -a : a) / 100, (a < 0 ? -a : a) % 100);
        }

        Delay_Ms(10);
    }
}
