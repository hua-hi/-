# 实施清单：MPU6050 驱动并显示数据到 OLED

## 实施清单

1. [创建 `User/mpu6050.h`：声明寄存器地址常量、数据结构 MPU6050_Data_t、初始化和读取函数, verify: 头文件编译无错误，声明完整, review:true]

2. [创建 `User/mpu6050.c`：实现软件 I2C（PB6=SCL, PB7=SDA，推挽），MPU6050_Init（唤醒+配置量程），MPU6050_Read（读6轴原始数据）, verify: 编译无 error, review:true]

3. [修改 `User/main.c`：主循环中调用 MPU6050_Read，将 6 轴数据用 OLED_ShowNum 显示在 4 行，100ms 刷新, verify: 编译通过，烧录后 OLED 显示数值且晃动时变化, review:true]

## 验证命令
- 编译：MounRiver Studio 构建，检查无 error/warning
- 功能：WHO_AM_I = 0x68 → 初始化成功；晃动板子 → 数值变化

## 停止条件
- WHO_AM_I 不返回 0x68 → 检查引脚接线和 I2C 地址
- 数值全为 0 → 检查寄存器读写逻辑
