# Design: TB6612电机驱动 + PID平衡控制

## 模块划分

```
User/
  motor.h / motor.c     — TB6612驱动层（TIM1 PWM + GPIO方向）
  pid.h   / pid.c       — PD控制器
main.c                  — 主循环集成
```

## motor 模块

### TIM1 PWM 配置
- 时钟：CH32L103 @ 96MHz
- 预分频：PSC = 9，TIM1 时钟 = 9.6MHz（但PSC+1=10，实际分频10）
  → TIM1_CLK = 96MHz / 10 = 9.6MHz
- 自动重装：ARR = 959
  → PWM频率 = 9.6MHz / 960 = 10kHz ✅
- CH1(PA8) = PWMA 左轮，CH2(PA9) = PWMB 右轮
- PWM模式1，占空比寄存器：CCR1 / CCR2，范围 0~960

### 方向控制逻辑（TB6612 真值表）
| 转向 | IN1 | IN2 |
|------|-----|-----|
| 正转 |  1  |  0  |
| 反转 |  0  |  1  |
| 刹车 |  1  |  1  |
| 滑行 |  0  |  0  |

### 接口
```c
void Motor_Init(void);
// speed: -1000~+1000，正=正转，负=反转，0=刹车
void Motor_SetSpeed(int16_t left, int16_t right);
```

内部实现：
```c
// speed > 0: IN1=1 IN2=0, PWM = speed
// speed < 0: IN1=0 IN2=1, PWM = -speed
// speed == 0: IN1=1 IN2=1, PWM = 0 (刹车)
// PWM值缩放：duty = |speed| * 960 / 1000
```

## pid 模块

### 位置式 PD（不加积分）
```c
typedef struct {
    float kp;
    float kd;
    float prev_error;
    float output;
} PD_t;

float PD_Compute(PD_t *pd, float error, float dt);
```

计算：
```
output = kp * error + kd * (error - prev_error) / dt
output = clamp(output, -1000, 1000)
```

### 初始调参建议
- Kp = 50.0f（推车有响应即可，不求稳）
- Kd = 1.0f
- 实际需要现场手动调节

## main.c 集成

```c
/* 平衡PD */
PD_t balance_pd = {50.0f, 1.0f, 0, 0};
float target_pitch = 0.0f;  /* 机械零点偏移，需要标定 */
float turn_bias = 0;        /* 差速偏置 */

/* 蓝牙指令处理 */
switch (bt_cmd) {
    case 'F': target_pitch -= 3.0f; bt_cmd = 'S'; break;
    case 'B': target_pitch += 3.0f; bt_cmd = 'S'; break;
    case 'L': turn_bias = -200; break;
    case 'R': turn_bias =  200; break;
    case 'S': target_pitch = 0.0f; turn_bias = 0; break;
}

/* PD计算 */
float error = pitch_kf.angle - target_pitch;
float pid_out = PD_Compute(&balance_pd, error, 0.01f);

/* 差速 */
Motor_SetSpeed((int16_t)(pid_out - turn_bias),
               (int16_t)(pid_out + turn_bias));
```

## 注意事项
- PA8/PA9 默认复用为 TIM1，**不需要 Remap**
- STBY 引脚 PB15 必须在 Motor_Init() 里拉高，否则电机不转
- target_pitch 需要实际安装后标定（车体不完全竖直时有偏置）
- 调试阶段先把 Kp 从小往大调，避免失控
