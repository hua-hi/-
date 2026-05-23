# Implement: TB6612电机驱动（阶段一）

## 实施清单

1. [新建 User/motor.h：声明 Motor_Init / Motor_SetSpeed, verify: 头文件无语法错误, review:false]

2. [新建 User/motor.c：TIM1 PWM（PA8/PA9，PSC=9，ARR=959，10kHz）+ GPIO方向（PB13/PB14/PB15/PA10/PA11）+ Motor_SetSpeed 实现, verify: 编译无错误, review:true]

3. [修改 main.c：包含 motor.h，Motor_Init() 加入初始化，主循环按 bt_cmd 调用 Motor_SetSpeed（F=500/500，B=-500/-500，S=0/0）, verify: 编译无错误，F/B/S 蓝牙指令控制电机, review:true]

## 验证
```bash
make -C obj/ -f makefile 2>&1 | tail -5
```
