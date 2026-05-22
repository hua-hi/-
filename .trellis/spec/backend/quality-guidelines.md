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
| MPU6050 SCL | PB6 | 硬件 I2C1 |
| MPU6050 SDA | PB7 | 硬件 I2C1 |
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
