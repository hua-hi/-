# PRD: MPU6050 驱动并显示数据到 OLED

## Goal
在 CH32V203C8T6 平衡车 PCB 上，通过软件 I2C 驱动 MPU6050 读取加速度和陀螺仪数据，并实时显示在 OLED 屏幕上。

## 硬件约束
- 芯片：CH32V203C8T6，RISC-V，144MHz
- MPU6050 引脚：PB6（SCL）、PB7（SDA）、PC13（INT，暂不使用）
- MPU6050 I2C 地址：0x68（AD0=GND，原理图确认）
- 通信方式：软件 I2C（推挽模式，与 OLED 驱动一致，无需外部上拉）
- OLED 已完成，接口：`OLED_ShowString` / `OLED_ShowNum`

## Requirements
1. 软件 I2C 初始化（PB6=SCL，PB7=SDA，推挽模式）
2. MPU6050 唤醒（写 PWR_MGMT_1 寄存器退出睡眠）
3. 配置量程：加速度 ±2g，陀螺仪 ±250°/s（默认量程）
4. 读取 6 轴原始数据：AccX / AccY / AccZ / GyroX / GyroY / GyroZ
5. OLED 实时显示（刷新频率约 100ms）：
   ```
   AX:XXXXX AY:XXXXX
   AZ:XXXXX
   GX:XXXXX GY:XXXXX
   GZ:XXXXX
   ```

## Acceptance Criteria
- [ ] MPU6050 初始化成功（WHO_AM_I 寄存器返回 0x68）
- [ ] OLED 第 0 行显示 AccX 和 AccY 原始值
- [ ] OLED 第 2 行显示 AccZ 原始值
- [ ] OLED 第 4 行显示 GyroX 和 GyroY 原始值
- [ ] OLED 第 6 行显示 GyroZ 原始值
- [ ] 数据每 100ms 刷新一次，晃动传感器时数值变化
- [ ] 编译无 error，无 warning

## 文件规划
| 文件 | 位置 | 说明 |
|------|------|------|
| `mpu6050.h` | `User/mpu6050.h` | 接口声明 + 寄存器定义 |
| `mpu6050.c` | `User/mpu6050.c` | 软件 I2C + MPU6050 驱动 |
| `main.c` | `User/main.c` | 主循环：读数据 → 显示 |

## Notes
- 软件 I2C 复用 OLED 相同模式（推挽），但是不同引脚（PB6/PB7 vs PB0/PB1），互不影响
- 本任务只读原始值，不做姿态解算（留给后续 PID 任务）
