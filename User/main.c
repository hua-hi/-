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
#include "encoder.h"
#include "pid.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* AI 调参安全限幅：限制最大 PWM 输出，防止电机转速过快
 * 调试阶段建议从 300 开始，稳定后再逐步放开 */
#define PWM_SAFE_LIMIT  500

/* USART3 RX 命令缓冲区（PB11，115200）
 * 扩大到48字节以容纳 llm-pid-tuner 的命令格式
 * 如 "SET KP:10.00 KI:0.05 KD:0.50" */
#define UART3_CMD_SIZE 48
static volatile char     uart3_buf[UART3_CMD_SIZE];
static volatile uint8_t  uart3_len   = 0;
static volatile uint8_t  uart3_ready = 0;

void USART3_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART3_IRQHandler(void)
{
    if (USART_GetITStatus(USART3, USART_IT_RXNE) != RESET) {
        char ch = (char)USART_ReceiveData(USART3);
        if (ch == '\n' || ch == '\r') {
            if (uart3_len > 0) uart3_ready = 1;
        } else if (uart3_len < UART3_CMD_SIZE - 1u) {
            uart3_buf[uart3_len++] = ch;
        }
    }
}

/* 角度格式化显示 */
static void show_angle(uint8_t x, uint8_t page, const char *label, float angle)
{
    int32_t  val    = (int32_t)(angle * 10.0f);
    uint32_t absval = (val < 0) ? (uint32_t)(-val) : (uint32_t)val;
    char buf[9];
    buf[0] = label[0]; buf[1] = label[1];
    buf[2] = (val < 0) ? '-' : '+';
    buf[3] = '0' + (absval / 1000 % 10);
    buf[4] = '0' + (absval / 100 % 10);
    buf[5] = '0' + (absval / 10 % 10);
    buf[6] = '.';
    buf[7] = '0' + (absval % 10);
    buf[8] = '\0';
    OLED_ShowString(x, page, buf);
}

/* 向串口打印有符号2位小数浮点（nano.specs 不支持 %f） */
static void print_f2(float x)
{
    int32_t  v  = (int32_t)(x * 100.0f);
    uint32_t av = (v < 0) ? (uint32_t)(-v) : (uint32_t)v;
    if (v < 0) printf("-");
    printf("%d.%02d", (int)(av / 100), (int)(av % 100));
}

/* 打印正值3位小数（用于 Kp/Ki/Kd 参数） */
static void print_f3(float x)
{
    int32_t  v  = (int32_t)(x * 1000.0f);
    uint32_t av = (v < 0) ? (uint32_t)(-v) : (uint32_t)v;
    printf("%d.%03d", (int)(av / 1000), (int)(av % 1000));
}

/* 解析 llm-pid-tuner 命令，同时兼容原有单字符格式
 * 支持：
 *   SET P:x.x I:x.x D:x.x
 *   SET KP:x.x KI:x.x KD:x.x
 *   PID x.x x.x x.x
 *   SETPOINT:x.x
 *   RESET
 *   STATUS
 *   P/D/Q/I/T + 数值（原有格式）
 */
static void parse_cmd(const char *s, PD_t *pd, PI_t *pi, float *target)
{
    if (strncmp(s, "SET ", 4) == 0 || strncmp(s, "set ", 4) == 0) {
        const char *p = s + 4;
        /* 查找 KP: 或 P: */
        const char *kp = strstr(p, "KP:");
        if (!kp) kp = strstr(p, "P:");
        const char *ki = strstr(p, "KI:");
        if (!ki) ki = strstr(p, "I:");
        const char *kd = strstr(p, "KD:");
        if (!kd) kd = strstr(p, "D:");
        if (kp) { while (*kp && *kp != ':') kp++; pd->kp = strtof(kp + 1, NULL); }
        if (ki) { while (*ki && *ki != ':') ki++; pi->ki = strtof(ki + 1, NULL); }
        if (kd) { while (*kd && *kd != ':') kd++; pd->kd = strtof(kd + 1, NULL); }
        pd->prev_error = 0.0f;
        pi->integral   = 0.0f;
        printf("# PID Updated: P="); print_f3(pd->kp);
        printf(" I="); print_f3(pi->ki);
        printf(" D="); print_f3(pd->kd);
        printf("\r\n");
    }
    else if (strncmp(s, "PID ", 4) == 0) {
        /* PID kp ki kd（空格分隔） */
        char *end;
        char *p = (char *)s + 4;
        pd->kp = strtof(p, &end); p = end;
        pi->ki = strtof(p, &end); p = end;
        pd->kd = strtof(p, NULL);
        pd->prev_error = 0.0f;
        pi->integral   = 0.0f;
        printf("# PID Updated: P="); print_f3(pd->kp);
        printf(" I="); print_f3(pi->ki);
        printf(" D="); print_f3(pd->kd);
        printf("\r\n");
    }
    else if (strncmp(s, "SETPOINT:", 9) == 0) {
        *target = strtof(s + 9, NULL);
        printf("# Setpoint="); print_f2(*target); printf("\r\n");
    }
    else if (strncmp(s, "RESET", 5) == 0) {
        pd->kp = 10.0f; pd->kd = 0.5f; pd->prev_error = 0.0f;
        pi->kp =  2.0f; pi->ki = 0.0f; pi->integral   = 0.0f;
        *target = 0.0f;
        printf("# Reset OK\r\n");
    }
    else if (strncmp(s, "STATUS", 6) == 0) {
        printf("# P="); print_f3(pd->kp);
        printf(" I="); print_f3(pi->ki);
        printf(" D="); print_f3(pd->kd);
        printf(" T="); print_f2(*target);
        printf("\r\n");
    }
    else {
        /* 原有单字符格式：P/D/Q/I/T + 数值 */
        float val = strtof(s + 1, NULL);
        int32_t v100 = (int32_t)(val * 100.0f);
        switch (s[0]) {
            case 'P': pd->kp    = val; break;
            case 'D': pd->kd    = val; break;
            case 'Q': pi->kp    = val; break;
            case 'I': pi->ki    = val; break;
            case 'T': *target   = val; break;
            default: return;
        }
        printf("OK %c=%d.%02d\r\n", s[0],
               v100 / 100, (v100 < 0 ? -v100 : v100) % 100);
    }
}

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(115200);

    /* USART3 RX（PB11）+ RXNE中断 */
    {
        GPIO_InitTypeDef  g;
        USART_InitTypeDef u;
        NVIC_InitTypeDef  n;
        RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOB, ENABLE);
        g.GPIO_Pin  = GPIO_Pin_11;
        g.GPIO_Mode = GPIO_Mode_IN_FLOATING;
        GPIO_Init(GPIOB, &g);
        u.USART_BaudRate            = 115200;
        u.USART_WordLength          = USART_WordLength_8b;
        u.USART_StopBits            = USART_StopBits_1;
        u.USART_Parity              = USART_Parity_No;
        u.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
        u.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
        USART_Init(USART3, &u);
        USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
        n.NVIC_IRQChannel                   = USART3_IRQn;
        n.NVIC_IRQChannelPreemptionPriority = 1;
        n.NVIC_IRQChannelSubPriority        = 2;
        n.NVIC_IRQChannelCmd                = ENABLE;
        NVIC_Init(&n);
    }

    printf("SystemClk:%d\r\n", SystemCoreClock);
    printf("# llm-pid-tuner protocol ready\r\n");

    OLED_Init();

    if (MPU6050_Init() != 0) {
        OLED_ShowString(0, 2, "MPU ERR!");
        while(1);
    }

    BT_Init();
    Motor_Init();
    Encoder_Init();

    /* Q=0.005（原0.001），减小滞后；R=0.1 保持 */
    Kalman1D_t pitch_kf = {0, 1.0f, 0.005f, 0.1f};
    Kalman1D_t roll_kf  = {0, 1.0f, 0.005f, 0.1f};

    PD_t angle_pd = {10.0f, 0.5f, 0.0f};
    PI_t speed_pi = {2.0f, 0.0f, 0.0f, 200.0f};

    MPU6050_Data_t mpu;
    float pid_out     = 0.0f;
    float angle_error = 0.0f;
    float turn        = 0.0f;  /* 差速转向量，正=右转，负=左转 */

    /* 校准：采集50次加速度计均值作为安装偏移零点，同步让卡尔曼收敛
     * 把车竖直放好再上电，OLED 显示 Ready 后即可使用
     * 蓝牙发 'C' 可随时重新校准（无需重启） */
    OLED_ShowString(0, 6, "Calibrat");
    {
        int i;
        float sum_ap = 0.0f;
        for (i = 0; i < 50; i++) {
            MPU6050_Read(&mpu);
            float _ax = mpu.acc_x / 16384.0f;
            float _ay = mpu.acc_y / 16384.0f;
            float _az = mpu.acc_z / 16384.0f;
            float _gx = mpu.gyro_x / 131.0f;
            float _gy = mpu.gyro_y / 131.0f;
            float _ap = atan2f(-_ax, sqrtf(_ay*_ay + _az*_az)) * 57.2957795f;
            float _ar = atan2f(_ay, _az) * 57.2957795f;
            sum_ap += _ap;
            Kalman1D_update(&pitch_kf, _ap, _gx, 0.01f);
            Kalman1D_update(&roll_kf,  _ar, _gy, 0.01f);
            Delay_Ms(10);
        }
        /* 用加速度计均值作为零点，直接反映物理安装角度 */
        pitch_kf.angle = sum_ap / 50.0f;
    }
    float target_pitch = pitch_kf.angle;   /* 安装偏移零点 */
    float zero_pitch   = target_pitch;
    printf("# Zero="); print_f2(target_pitch); printf(" deg\r\n");
    OLED_ShowString(0, 6, "Ready!  ");

    while(1)
    {
        MPU6050_Read(&mpu);

        float ax = mpu.acc_x / 16384.0f;
        float ay = mpu.acc_y / 16384.0f;
        float az = mpu.acc_z / 16384.0f;
        float gx = mpu.gyro_x / 131.0f;
        float gy = mpu.gyro_y / 131.0f;

        float accel_pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 57.2957795f;
        float accel_roll  = atan2f(ay, az) * 57.2957795f;

        Kalman1D_update(&pitch_kf, accel_pitch, gx, 0.01f);
        Kalman1D_update(&roll_kf,  accel_roll,  gy, 0.01f);

        int16_t enc_l = Encoder_GetLeft();
        int16_t enc_r = Encoder_GetRight();
        float   speed = (enc_l + enc_r) / 2.0f;

        /* 命令解析 */
        if (uart3_ready) {
            uart3_buf[uart3_len] = '\0';
            parse_cmd((const char *)uart3_buf, &angle_pd, &speed_pi, &target_pitch);
            uart3_len   = 0;
            uart3_ready = 0;
        }

        /* 蓝牙超时 */
        if (bt_timeout_cnt < 0xFFFF) bt_timeout_cnt++;
        if (bt_timeout_cnt >= 50) bt_cmd = BT_CMD_STOP;

        switch (bt_cmd) {
            case BT_CMD_FORWARD:  target_pitch -= 2.0f; bt_cmd = BT_CMD_STOP; break;
            case BT_CMD_BACKWARD: target_pitch += 2.0f; bt_cmd = BT_CMD_STOP; break;
            case BT_CMD_LEFT:     turn = -150.0f;        bt_cmd = BT_CMD_STOP; break;
            case BT_CMD_RIGHT:    turn =  150.0f;        bt_cmd = BT_CMD_STOP; break;
            case BT_CMD_STOP:     target_pitch = zero_pitch; turn = 0.0f; break;
            case BT_CMD_CALIB:
            {
                /* 采集50次加速度计均值重新设定零点，同步重置卡尔曼 */
                float sum_ap = 0.0f;
                int ci;
                Motor_SetSpeed(0, 0);
                OLED_ShowString(0, 6, "ReCalib!");
                for (ci = 0; ci < 50; ci++) {
                    MPU6050_Data_t _m;
                    MPU6050_Read(&_m);
                    float _ax = _m.acc_x / 16384.0f;
                    float _ay = _m.acc_y / 16384.0f;
                    float _az = _m.acc_z / 16384.0f;
                    float _gx = _m.gyro_x / 131.0f;
                    float _gy = _m.gyro_y / 131.0f;
                    float _ap = atan2f(-_ax, sqrtf(_ay*_ay + _az*_az)) * 57.2957795f;
                    float _ar = atan2f(_ay, _az) * 57.2957795f;
                    sum_ap += _ap;
                    Kalman1D_update(&pitch_kf, _ap, _gx, 0.01f);
                    Kalman1D_update(&roll_kf,  _ar, _gy, 0.01f);
                    Delay_Ms(10);
                }
                zero_pitch   = sum_ap / 50.0f;
                target_pitch = zero_pitch;
                pitch_kf.angle = zero_pitch;
                speed_pi.integral = 0.0f;
                printf("# Recalib="); print_f2(zero_pitch); printf(" deg\r\n");
                OLED_ShowString(0, 6, "Ready!  ");
                bt_cmd = BT_CMD_STOP;
                break;
            }
            default: break;
        }

        /* 串级平衡控制
         * D 项直接使用陀螺仪角速度 gx（无卡尔曼滞后），
         * P 项使用卡尔曼滤波角度（抗加速度计噪声） */
        angle_error        = pitch_kf.angle - target_pitch;
        float angle_out    = angle_pd.kp * angle_error - angle_pd.kd * gx;
        if (angle_out >  1000.0f) angle_out =  1000.0f;
        if (angle_out < -1000.0f) angle_out = -1000.0f;
        float target_speed = angle_out;
        if (target_speed >  300.0f) target_speed =  300.0f;
        if (target_speed < -300.0f) target_speed = -300.0f;

        float speed_error = target_speed - speed;
        pid_out = PI_Compute(&speed_pi, speed_error, 0.01f);

        if (pid_out >  PWM_SAFE_LIMIT) pid_out =  PWM_SAFE_LIMIT;
        if (pid_out < -PWM_SAFE_LIMIT) pid_out = -PWM_SAFE_LIMIT;
        Motor_SetSpeed((int16_t)(pid_out - turn), (int16_t)(pid_out + turn));

        /* 每100ms发一次波形（pid_tuner.html 格式）+ 每1s广播参数 */
        static uint8_t refresh_cnt = 0;
        static uint8_t param_cnt   = 0;
        if (++refresh_cnt >= 10) {
            refresh_cnt = 0;
            /* CSV：±angle,±target,pid_out */
            int32_t iv_a = (int32_t)(pitch_kf.angle * 100.0f);
            int32_t iv_t = (int32_t)(target_pitch   * 100.0f);
            int32_t iv_p = (int32_t)pid_out;
            printf("%c%d.%02d,%c%d.%02d,%d\r\n",
                   iv_a<0?'-':'+', (iv_a<0?-iv_a:iv_a)/100, (iv_a<0?-iv_a:iv_a)%100,
                   iv_t<0?'-':'+', (iv_t<0?-iv_t:iv_t)/100, (iv_t<0?-iv_t:iv_t)%100,
                   (int)iv_p);

            /* 每1s广播当前参数，让 pid_tuner.html 同步滑块 */
            if (++param_cnt >= 10) {
                param_cnt = 0;
                int32_t kp100 = (int32_t)(angle_pd.kp * 100.0f);
                int32_t kd100 = (int32_t)(angle_pd.kd * 100.0f);
                int32_t tg100 = (int32_t)(target_pitch * 100.0f);
                printf("#P=%d.%02d,D=%d.%02d,T=%c%d.%02d\r\n",
                       kp100/100, kp100%100,
                       kd100/100, kd100%100,
                       tg100<0?'-':'+',
                       (tg100<0?-tg100:tg100)/100, (tg100<0?-tg100:tg100)%100);
            }
        }

        /* 每100ms刷新OLED */
        static uint8_t oled_cnt = 0;
        if (++oled_cnt >= 10) {
            oled_cnt = 0;
            show_angle(0, 0, "P:", pitch_kf.angle);
            show_angle(0, 2, "R:", roll_kf.angle);
            char cmd_str[7] = "CMD: ";
            cmd_str[4] = (char)bt_cmd;
            OLED_ShowString(0, 4, cmd_str);
        }

        /* 每500ms发一次蓝牙（9600波特率发送阻塞约25ms，不能放100ms循环里） */
        static uint8_t bt_send_cnt = 0;
        if (++bt_send_cnt >= 50) {
            bt_send_cnt = 0;
            BT_SendAngle(pitch_kf.angle);
            BT_SendEncoder(enc_l, enc_r);
        }

        Delay_Ms(10);
    }
}
