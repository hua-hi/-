#include "motor.h"

/* TB6612 引脚定义
 * PWMA=PA8(TIM1_CH1)  AIN1=PB14  AIN2=PB13  STBY=PB15
 * PWMB=PA9(TIM1_CH2)  BIN1=PA11  BIN2=PA10
 */
#define PWM_MAX  960   /* ARR=959，满占空比 */

static void set_dir_left(int16_t speed)
{
    if (speed > 0) {
        GPIO_SetBits(GPIOB, GPIO_Pin_14);
        GPIO_ResetBits(GPIOB, GPIO_Pin_13);
    } else if (speed < 0) {
        GPIO_ResetBits(GPIOB, GPIO_Pin_14);
        GPIO_SetBits(GPIOB, GPIO_Pin_13);
    } else {
        GPIO_SetBits(GPIOB, GPIO_Pin_14);
        GPIO_SetBits(GPIOB, GPIO_Pin_13);   /* 刹车 */
    }
}

static void set_dir_right(int16_t speed)
{
    if (speed > 0) {
        GPIO_SetBits(GPIOA, GPIO_Pin_11);
        GPIO_ResetBits(GPIOA, GPIO_Pin_10);
    } else if (speed < 0) {
        GPIO_ResetBits(GPIOA, GPIO_Pin_11);
        GPIO_SetBits(GPIOA, GPIO_Pin_10);
    } else {
        GPIO_SetBits(GPIOA, GPIO_Pin_11);
        GPIO_SetBits(GPIOA, GPIO_Pin_10);   /* 刹车 */
    }
}

void Motor_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOB |
                          RCC_PB2Periph_TIM1, ENABLE);

    /* PA8/PA9 复用推挽输出（TIM1_CH1/CH2） */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10/PA11 方向控制 推挽输出 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PB13/PB14 方向控制 + PB15 STBY 推挽输出 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* STBY 上电拉高使能 TB6612 */
    GPIO_SetBits(GPIOB, GPIO_Pin_15);

    /* TIM1 基础配置：96MHz / 10 / 960 = 10kHz */
    TIM_TimeBaseStructure.TIM_Period        = 959;   /* ARR */
    TIM_TimeBaseStructure.TIM_Prescaler     = 9;     /* PSC */
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);

    /* CH1/CH2 PWM模式1 */
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse       = 0;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_High;
    TIM_OC1Init(TIM1, &TIM_OCInitStructure);
    TIM_OC2Init(TIM1, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);   /* TIM1 需要主输出使能 */
    TIM_Cmd(TIM1, ENABLE);

    /* 初始刹车状态 */
    Motor_SetSpeed(0, 0);
}

void Motor_SetSpeed(int16_t left, int16_t right)
{
    uint16_t duty_l, duty_r;

    /* 限幅 */
    if (left  >  1000) left  =  1000;
    if (left  < -1000) left  = -1000;
    if (right >  1000) right =  1000;
    if (right < -1000) right = -1000;

    set_dir_left(left);
    set_dir_right(right);

    duty_l = (uint16_t)((left  < 0 ? -left  : left)  * PWM_MAX / 1000);
    duty_r = (uint16_t)((right < 0 ? -right : right) * PWM_MAX / 1000);

    TIM_SetCompare1(TIM1, duty_l);
    TIM_SetCompare2(TIM1, duty_r);
}
