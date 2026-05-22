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

/*
 *@Note
 *USART Print debugging routine:
 *USART1_Tx(PA9).
 *This example demonstrates using USART1(PA9) as a print debug port output.
 *
 */

#include "debug.h"
#include "oled.h"
#include "mpu6050.h"

/* Global typedef */

/* Global define */

/* Global Variable */

/*********************************************************************
 * @fn      main
 *
 * @brief   Main program.
 *
 * @return  none
 */
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(115200);
    printf("SystemClk:%d\r\n", SystemCoreClock);
    printf("ChipID:%08x\r\n", DBGMCU_GetCHIPID());

    OLED_Init();

    uint8_t who = mpu_debug_who_am_i(); /* 先显示WHO_AM_I原始值 */
    OLED_ShowString(0, 0, "WHO:");
    OLED_ShowNum(32, 0, who, 3);

    if (MPU6050_Init() != 0) {
        OLED_ShowString(0, 2, "MPU ERR!");
        while(1);
    }

    OLED_ShowString(0, 0, "AX:     AY:     ");
    OLED_ShowString(0, 2, "AZ:             ");
    OLED_ShowString(0, 4, "GX:     GY:     ");
    OLED_ShowString(0, 6, "GZ:             ");

    MPU6050_Data_t mpu;

    while(1)
    {
        MPU6050_Read(&mpu);

        OLED_ShowNum(16, 0, mpu.acc_x,  6);
        OLED_ShowNum(80, 0, mpu.acc_y,  6);
        OLED_ShowNum(16, 2, mpu.acc_z,  6);
        OLED_ShowNum(16, 4, mpu.gyro_x, 6);
        OLED_ShowNum(80, 4, mpu.gyro_y, 6);
        OLED_ShowNum(16, 6, mpu.gyro_z, 6);

        Delay_Ms(10);
    }
}
