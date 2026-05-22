# PRD: 卡尔曼滤波姿态角度显示

## Goal
在 CH32V203C8T6 平衡车 PCB 上，对 MPU6050 的 6 轴数据进行卡尔曼滤波，
计算 Pitch（前后倾角）和 Roll（左右倾角），并实时显示在 OLED 上，精度 0.1°。

## 硬件约束
- 芯片：CH32V203C8T6，RISC-V，144MHz，软浮点
- MPU6050：已初始化（±2g / ±250°/s），采样率 125Hz
- OLED：128×64，8×16 字体，4 显示行（page 0/2/4/6）
- dt：固定 10ms（Delay_Ms(10) 主循环）

## Requirements
1. 实现 1D 卡尔曼滤波器结构体与函数（可复用于 Pitch 和 Roll 两个轴）
2. 加速度计角度计算：
   - Pitch = atan2f(-acc_x, sqrtf(acc_y² + acc_z²)) × 180/π
   - Roll  = atan2f(acc_y, acc_z) × 180/π
3. 卡尔曼融合：加速度计角度（量测）+ 陀螺仪积分（预测）
4. OLED 替换显示为角度（一位小数，带符号）
5. 刷新率保持 10ms（100Hz）

## OLED 显示布局
```
P: +015.3
R:  -002.7
```
- Row 0 (page 0)：Pitch 标签 + 角度值（带符号，XXX.X 格式）
- Row 2 (page 2)：Roll 标签 + 角度值（带符号，XXX.X 格式）
- Row 4/6：留空（供后续 PID 调试）

## Acceptance Criteria
- [ ] Pitch / Roll 角度以 0.1° 精度在 OLED 上稳定显示
- [ ] 平放时 Pitch ≈ 0°、Roll ≈ 0°（±3° 以内）
- [ ] 前后倾斜时 Pitch 随倾斜方向变化，符号正确
- [ ] 左右倾斜时 Roll 随倾斜方向变化，符号正确
- [ ] 数值平滑无明显抖动（卡尔曼滤波生效）
- [ ] 编译无 error，无 warning

## 文件规划
| 文件 | 操作 | 说明 |
|------|------|------|
| `User/kalman.h` | 新建 | Kalman 结构体 + 函数声明 |
| `User/kalman.c` | 新建 | 1D Kalman 滤波实现 |
| `User/main.c` | 修改 | 角度计算 + OLED 角度显示，替换原始数据显示 |

## Notes
- 使用 math.h 的 atan2f / sqrtf，MounRiver Studio 默认链接 libm
- 卡尔曼参数初始值：Q=0.001，R=0.1，P=1.0
- 陀螺仪 ±250°/s，LSB=131：gyro_rate = gyro_raw / 131.0f（°/s）
- 加速度 ±2g，LSB=16384：acc = acc_raw / 16384.0f（g）
- 轴映射依赖 MPU6050 安装方向，实机测试后可能需调整符号
