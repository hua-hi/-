# PRD: OLED 驱动开发

## Goal
在 CH32V203C8T6 平衡车 PCB 上，通过软件 I2C 驱动 SSD1306 OLED 显示屏，提供基础显示功能供调试和状态展示使用。

## 硬件约束
- 芯片：CH32V203C8T6，RISC-V，144MHz
- OLED 引脚：PB0（SCL）、PB1（SDA）
- 通信方式：软件 I2C（bit-bang），因为 PB0/PB1 不是硬件 I2C 引脚
- 硬件 I2C1（PB6=SCL / PB7=SDA）已被 MPU6050 占用，不可复用
- OLED 控制器：SSD1315（128×64 像素，0.96"，I2C 地址 0x3C，与 SSD1306 兼容）
- 固件库：WCH 标准外设库（API 风格同 STM32 StdPeriph）

## Requirements
1. 软件 I2C 初始化（PB0/PB1，开漏模式，上拉）
2. SSD1306 初始化序列
3. 清屏功能
4. ASCII 字符显示（8×16 字体）
5. 字符串显示
6. 整数数字显示（用于显示 PID 参数、速度值等调试信息）

## Acceptance Criteria
- [ ] OLED 上电后正确初始化，不花屏
- [ ] `OLED_ShowString(0, 0, "Hello!")` 能在第 0 行显示字符串
- [ ] `OLED_ShowNum(0, 2, 1234, 4)` 能显示数字 1234
- [ ] 清屏后屏幕全黑
- [ ] 编译无 error，无 warning

## 文件规划
| 文件 | 位置 | 说明 |
|------|------|------|
| `oled.h` | `User/oled.h` | 接口声明 |
| `oled.c` | `User/oled.c` | 驱动实现（含软件 I2C） |
| `oledfont.h` | `User/oledfont.h` | ASCII 字体数据 |

## Notes
- 硬件 I2C 驱动留给 MPU6050 任务，本任务只做软件 I2C
- 图形绘制、中文字符不在本任务范围
