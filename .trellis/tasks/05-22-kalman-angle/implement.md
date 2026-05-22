# 实施清单：卡尔曼滤波姿态角度显示

## 实施清单

1. [新建 `User/kalman.h`：定义 Kalman1D_t 结构体（angle, P, Q, R）和 Kalman1D_update 函数声明, verify: 头文件可被 main.c 包含，无语法错误, review:true]

2. [新建 `User/kalman.c`：实现 Kalman1D_update(Kalman1D_t *kf, float accel_angle, float gyro_rate, float dt)，预测步骤 angle+=gyro_rate*dt / P+=Q，更新步骤 K=P/(P+R) / angle+=K*(accel_angle-angle) / P=(1-K)*P, verify: 逻辑符合标准1D卡尔曼方程, review:true]

3. [修改 `User/main.c`：include kalman.h 和 math.h，初始化两个 Kalman1D_t（pitch_kf, roll_kf，Q=0.001 R=0.1 P=1.0），主循环中计算 accel_pitch/accel_roll（atan2f），调用 Kalman1D_update 得到滤波角度，替换 OLED 显示为 Pitch/Roll 角度（带符号，一位小数），移除旧的6轴原始数据显示, verify: 编译通过，OLED显示"P:±XXX.X"和"R:±XXX.X"两行角度, review:true]

## OLED 角度显示格式

使用静态辅助函数将 float 角度格式化并显示：
```c
/* 在 main.c 内定义（不放 oled.h，避免引入 float 依赖） */
static void show_angle(uint8_t x, uint8_t page, const char *label, float angle);
```

实现：
1. 显示 label（如 "P:"）
2. 乘以 10 取整得 int32_t val（保留一位小数）
3. 显示符号（正/负）
4. 整数部分 = abs(val) / 10
5. 小数部分 = abs(val) % 10
6. 拼接为字符串或逐段调用 OLED_ShowNum

## 验证命令
- 编译：MounRiver Studio 构建，检查无 error/warning
- 功能：平放 Pitch≈0 Roll≈0；前倾 Pitch 正变化；右倾 Roll 正变化

## 停止条件
- 编译报 atan2f/sqrtf 未定义 → 检查是否需要手动在 Makefile/ld 加 -lm
- 角度方向相反 → 调整 atan2f 参数符号
- 数值跳动剧烈 → 增大 R（量测噪声权重）
