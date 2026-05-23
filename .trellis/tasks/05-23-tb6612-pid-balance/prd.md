# PRD: TB6612电机驱动（阶段一）

## Goal
实现 TB6612FNG 双路电机驱动，蓝牙指令控制前进/后退/停止，验证电机方向和速度正常。

## 硬件引脚

| 信号 | 引脚 | 说明 |
|------|------|------|
| PWMA | PA8  | TIM1_CH1，左轮PWM |
| AIN1 | PB14 | 左轮方向1 |
| AIN2 | PB13 | 左轮方向2 |
| STBY | PB15 | TB6612使能（高电平有效） |
| BIN1 | PA11 | 右轮方向1 |
| BIN2 | PA10 | 右轮方向2 |
| PWMB | PA9  | TIM1_CH2，右轮PWM |

## Requirements

- TIM1 CH1/CH2 输出 10kHz PWM，分辨率 0~1000
- GPIO 控制方向（正转/反转/刹车）
- STBY 上电后拉高
- 对外接口：`Motor_Init()` / `Motor_SetSpeed(int16_t left, int16_t right)`
- 蓝牙 `F`：固定速度前进；`B`：固定速度后退；`S`：停止

## Acceptance Criteria

- [ ] 编译无错误
- [ ] 上电静止（bt_cmd=S 时 PWM=0）
- [ ] 发 `F` 两轮同向前进，发 `B` 两轮同向后退
- [ ] 发 `S` 两轮停止

## Out of Scope（后续再加）
- PID 平衡控制
- L/R 转弯差速
- 编码器测速
