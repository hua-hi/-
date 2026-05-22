# CH32V203 嵌入式开发规范

> 本项目芯片：CH32V203C8T6（RISC-V 144MHz，WCH 南京沁恒）
> 固件库：WCH 标准外设库（StdPeriph 风格，但 API 命名有差异）

---

## CH32V203 API 命名规范（与 STM32 的关键差异）

### RCC 时钟使能

```c
/* ❌ 错误：STM32 写法，CH32V203 编译报错 */
RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

/* ✅ 正确：CH32V203 写法，去掉 'A' */
RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOB, ENABLE);
```

常用常量对照：

| STM32（错误） | CH32V203（正确） |
|---|---|
| `RCC_APB2Periph_GPIOA` | `RCC_PB2Periph_GPIOA` |
| `RCC_APB2Periph_GPIOB` | `RCC_PB2Periph_GPIOB` |
| `RCC_APB2Periph_USART1` | `RCC_PB2Periph_USART1` |
| `RCC_APB1PeriphClockCmd` | `RCC_PB1PeriphClockCmd` |

---

## 软件 I2C（bit-bang）规范

### GPIO 模式选择

```c
/* ❌ 开漏模式：需要外部上拉电阻，PCB 无上拉时 I2C 无法工作 */
GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;

/* ✅ 推挽模式：单主机软件 I2C 场景，无需外部上拉 */
GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
```

> **Gotcha**：本项目 PCB（插件版 V1.1）的 PB0/PB1 连接 OLED，**无外部上拉电阻**。
> 必须使用推挽输出，否则 SDA/SCL 无法被拉高，OLED 不响应。

### OLED（SSD1315）引脚分配

| 引脚 | 功能 | GPIO |
|------|------|------|
| SCL | I2C 时钟 | PB0 |
| SDA | I2C 数据 | PB1 |

I2C 地址：`0x3C`（SA0=GND）

### delay 循环必须加 volatile（关键 Gotcha）

```c
/* ❌ 错误：GCC 会优化掉此循环（无副作用），实际延时为 0 */
static void i2c_delay(void) {
    uint8_t i = 200;
    while (i--);
}

/* ✅ 正确：volatile 阻止编译器优化，确保循环真实执行 */
static void i2c_delay(void) {
    volatile uint8_t i = 200;
    while (i--);
}
```

> **Gotcha**：CH32V203 @ 144MHz，若 delay 被优化掉，软件 I2C 时钟频率将远超器件极限（如 MPU6050 最大 400kHz），
> 导致读数全错。症状：无论把 i 改成多大数值，结果完全一样 → 说明循环已被优化掉，加 `volatile` 即可。

### SDA 模式快速切换（直接写 CFGLR 寄存器）

读操作需要将 SDA 切换为输入；比 `GPIO_Init()` 更快，避免影响 I2C 时序：

```c
/* CH32V203 CFGLR：每个引脚 4 位，PB7 对应 bits[31:28]
 * 浮空输入：CNF=01, MODE=00 → 0x4
 * 推挽输出 50MHz：CNF=00, MODE=11 → 0x3
 */
#define SDA_TO_INPUT()  (GPIOB->CFGLR = (GPIOB->CFGLR & ~((uint32_t)0xF << 28)) | ((uint32_t)0x4 << 28))
#define SDA_TO_OUTPUT() (GPIOB->CFGLR = (GPIOB->CFGLR & ~((uint32_t)0xF << 28)) | ((uint32_t)0x3 << 28))
```

引脚位移对照（CFGLR 控制 PB0–PB7，每引脚 4 位）：

| 引脚 | bits |
|------|------|
| PB0 | [3:0] |
| PB1 | [7:4] |
| PB6 | [27:24] |
| PB7 | [31:28] |

---

## 字体数组头文件规范

```c
/* ❌ 错误：非 static，多文件包含时链接报重复符号 */
const unsigned char F8X16[][16] = { ... };

/* ✅ 正确：加 static，限定编译单元作用域 */
static const unsigned char F8X16[][16] = { ... };
```

---

## 硬件资源分配（平衡车 PCB 插件版 V1.1）

| 外设 | 引脚 | 备注 |
|------|------|------|
| OLED SCL | PB0 | 软件 I2C，推挽 |
| OLED SDA | PB1 | 软件 I2C，推挽 |
| MPU6050 SCL | PB6 | 软件 I2C，推挽 |
| MPU6050 SDA | PB7 | 软件 I2C，推挽 |
| MPU6050 INT | PC13 | 外部中断 |
| TB6612 PWMA | PA8 | TIM1_CH1 |
| TB6612 AIN2 | PB13 | GPIO |
| TB6612 AIN1 | PB14 | GPIO |
| TB6612 STBY | PB15 | GPIO |
| TB6612 PWMB | PA9 | TIM1_CH2 |
| TB6612 BIN1 | PA10 | GPIO |
| TB6612 BIN2 | PA11 | GPIO |
| 蓝牙 TX/RX | PA3/PA2 | USART2 |
| 蓝牙 TX/RX | PB10/PB11 | USART3 |

---

## MPU6050 配置规范

### DLPF 选择建议

| 用途 | DLPF 值 | 带宽 | 建议 |
|------|---------|------|------|
| 原始数据显示 | `0x06` | 5Hz | 适合静态显示，响应慢 |
| **平衡车 PID（推荐）** | `0x03` | 44Hz | 动态响应好，噪声适中 |
| 高动态 | `0x01` | 188Hz | 噪声较大，需配合卡尔曼 |

> **注意**：DLPF=6（5Hz）对平衡车 PID 响应过于保守，会带来约 32ms（1/(2π×5Hz)）的群延迟，
> 可能导致控制系统不稳定。PID 任务中务必改为 `DLPF=3`。

### MPU6050 寄存器初始化顺序

```c
mpu_write_reg(MPU_REG_PWR_MGMT_1,  0x00); /* 1. 先唤醒，否则后续寄存器写入无效 */
mpu_write_reg(MPU_REG_SMPLRT_DIV,  0x07); /* 2. 采样率分频：125Hz */
mpu_write_reg(MPU_REG_CONFIG,       0x03); /* 3. DLPF=3（44Hz），PID 任务推荐 */
mpu_write_reg(MPU_REG_GYRO_CONFIG,  0x00); /* 4. 陀螺仪 ±250°/s，LSB=131 */
mpu_write_reg(MPU_REG_ACCEL_CONFIG, 0x00); /* 5. 加速度 ±2g，LSB=16384 */
```

### 数据读取（14 字节突发读）

```c
/* 从 0x3B 连续读 14 字节：AccXYZ(6) + Temp(2) + GyroXYZ(6) */
mpu_read_regs(MPU_REG_ACCEL_XOUT_H, buf, 14);
data->acc_x  = (int16_t)((buf[0]  << 8) | buf[1]);
/* buf[6..7] 温度，跳过 */
data->gyro_x = (int16_t)((buf[8]  << 8) | buf[9]);
```

量程换算：
- 加速度：`acc_x / 16384.0f` → 单位 g
- 陀螺仪：`gyro_x / 131.0f` → 单位 °/s

