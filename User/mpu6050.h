#ifndef __MPU6050_H
#define __MPU6050_H

#include "debug.h"

/* 软件I2C引脚：PB6=SCL，PB7=SDA */
#define MPU_SCL_GPIO    GPIOB
#define MPU_SDA_GPIO    GPIOB
#define MPU_SCL_PIN     GPIO_Pin_6
#define MPU_SDA_PIN     GPIO_Pin_7

/* MPU6050 I2C地址（AD0=GND） */
#define MPU_ADDR        0x68

/* 常用寄存器地址 */
#define MPU_REG_SMPLRT_DIV      0x19  /* 采样率分频 */
#define MPU_REG_CONFIG          0x1A  /* 低通滤波配置 */
#define MPU_REG_GYRO_CONFIG     0x1B  /* 陀螺仪量程 */
#define MPU_REG_ACCEL_CONFIG    0x1C  /* 加速度量程 */
#define MPU_REG_ACCEL_XOUT_H    0x3B  /* 加速度X高字节（连续6轴共14字节） */
#define MPU_REG_TEMP_OUT_H      0x41  /* 温度高字节 */
#define MPU_REG_GYRO_XOUT_H     0x43  /* 陀螺仪X高字节 */
#define MPU_REG_PWR_MGMT_1      0x6B  /* 电源管理1（睡眠控制） */
#define MPU_REG_WHO_AM_I        0x75  /* 设备ID，固定返回0x68 */

/* 6轴原始数据结构 */
typedef struct {
    int16_t acc_x;
    int16_t acc_y;
    int16_t acc_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
} MPU6050_Data_t;

uint8_t MPU6050_Init(void);                   /* 返回0成功，1失败 */
void    MPU6050_Read(MPU6050_Data_t *data);
uint8_t mpu_debug_who_am_i(void);             /* 调试用：返回WHO_AM_I原始值 */

#endif
