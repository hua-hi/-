#include "mpu6050.h"

/* ---- 软件I2C底层（PB6=SCL, PB7=SDA，推挽模式） ---- */

#define SCL_H()  GPIO_SetBits(MPU_SCL_GPIO, MPU_SCL_PIN)
#define SCL_L()  GPIO_ResetBits(MPU_SCL_GPIO, MPU_SCL_PIN)
#define SDA_H()  GPIO_SetBits(MPU_SDA_GPIO, MPU_SDA_PIN)
#define SDA_L()  GPIO_ResetBits(MPU_SDA_GPIO, MPU_SDA_PIN)

static void mpu_i2c_delay(void)
{
    /* volatile防止编译器优化掉此循环，保证I2C速率 < 400kHz */
    volatile uint8_t i = 60; /* 96MHz下约0.6μs，I2C约400kHz（原200偏慢） */
    while (i--);
}

static void mpu_i2c_start(void)
{
    SDA_H(); SCL_H(); mpu_i2c_delay();
    SDA_L(); mpu_i2c_delay();
    SCL_L(); mpu_i2c_delay();
}

static void mpu_i2c_stop(void)
{
    SDA_L(); SCL_H(); mpu_i2c_delay();
    SDA_H(); mpu_i2c_delay();
}

static void mpu_i2c_write_byte(uint8_t dat)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        if (dat & 0x80) SDA_H();
        else            SDA_L();
        dat <<= 1;
        mpu_i2c_delay();
        SCL_H(); mpu_i2c_delay();
        SCL_L(); mpu_i2c_delay();
    }
    /* 读ACK（忽略） */
    SDA_H();
    SCL_H(); mpu_i2c_delay();
    SCL_L(); mpu_i2c_delay();
}

/* SDA快速模式切换（直接写CFGLR寄存器，比GPIO_Init快）
 * PB7对应CFGLR bits[31:28]
 * 浮空输入: CNF=01,MODE=00 → 0x4
 * 推挽输出50MHz: CNF=00,MODE=11 → 0x3
 */
#define SDA_TO_INPUT()  (GPIOB->CFGLR = (GPIOB->CFGLR & ~((uint32_t)0xF << 28)) | ((uint32_t)0x4 << 28))
#define SDA_TO_OUTPUT() (GPIOB->CFGLR = (GPIOB->CFGLR & ~((uint32_t)0xF << 28)) | ((uint32_t)0x3 << 28))

/* 读一个字节，send_ack=1发ACK，send_ack=0发NACK */
static uint8_t mpu_i2c_read_byte(uint8_t send_ack)
{
    uint8_t i, dat = 0;

    SDA_TO_INPUT(); /* SDA切为浮空输入 */

    for (i = 0; i < 8; i++) {
        SCL_H(); mpu_i2c_delay();
        dat <<= 1;
        if (GPIO_ReadInputDataBit(MPU_SDA_GPIO, MPU_SDA_PIN)) {
            dat |= 0x01;
        }
        SCL_L(); mpu_i2c_delay();
    }

    SDA_TO_OUTPUT(); /* SDA切回推挽输出 */

    /* 发送 ACK 或 NACK */
    if (send_ack) SDA_L();
    else          SDA_H();
    SCL_H(); mpu_i2c_delay();
    SCL_L(); mpu_i2c_delay();
    SDA_H();

    return dat;
}

/* ---- MPU6050 寄存器读写 ---- */

static void mpu_write_reg(uint8_t reg, uint8_t val)
{
    mpu_i2c_start();
    mpu_i2c_write_byte((MPU_ADDR << 1) | 0); /* 写地址 */
    mpu_i2c_write_byte(reg);
    mpu_i2c_write_byte(val);
    mpu_i2c_stop();
}

static uint8_t mpu_read_reg(uint8_t reg)
{
    uint8_t val;
    mpu_i2c_start();
    mpu_i2c_write_byte((MPU_ADDR << 1) | 0); /* 写地址，发寄存器号 */
    mpu_i2c_write_byte(reg);
    mpu_i2c_start();                          /* 重复START */
    mpu_i2c_write_byte((MPU_ADDR << 1) | 1); /* 读地址 */
    val = mpu_i2c_read_byte(0);              /* 读一字节，发NACK */
    mpu_i2c_stop();
    return val;
}

/* 连续读 len 字节，从 reg 开始 */
static void mpu_read_regs(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;
    mpu_i2c_start();
    mpu_i2c_write_byte((MPU_ADDR << 1) | 0);
    mpu_i2c_write_byte(reg);
    mpu_i2c_start();
    mpu_i2c_write_byte((MPU_ADDR << 1) | 1);
    for (i = 0; i < len; i++) {
        buf[i] = mpu_i2c_read_byte(i < (len - 1u) ? 1 : 0); /* 最后一字节发NACK */
    }
    mpu_i2c_stop();
}

/* ---- 公开接口 ---- */

uint8_t mpu_debug_who_am_i(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOB, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = MPU_SCL_PIN | MPU_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    SCL_H(); SDA_H();
    Delay_Ms(100);
    return mpu_read_reg(MPU_REG_WHO_AM_I);
}

uint8_t MPU6050_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOB, ENABLE);

    /* PB6/PB7 推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = MPU_SCL_PIN | MPU_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    SCL_H(); SDA_H();
    Delay_Ms(100);

    /* 验证设备ID */
    if (mpu_read_reg(MPU_REG_WHO_AM_I) != MPU_ADDR) {
        return 1; /* 初始化失败 */
    }

    mpu_write_reg(MPU_REG_PWR_MGMT_1,   0x00); /* 唤醒，使用内部8MHz时钟 */
    mpu_write_reg(MPU_REG_SMPLRT_DIV,   0x07); /* 采样率 = 1kHz / (1+7) = 125Hz */
    mpu_write_reg(MPU_REG_CONFIG,        0x03); /* DLPF：低通滤波44Hz，延迟4.9ms（原5Hz/98ms延迟已修复） */
    mpu_write_reg(MPU_REG_GYRO_CONFIG,   0x00); /* 陀螺仪 ±250°/s */
    mpu_write_reg(MPU_REG_ACCEL_CONFIG,  0x00); /* 加速度 ±2g */

    return 0;
}

void MPU6050_Read(MPU6050_Data_t *data)
{
    uint8_t buf[14];
    /* 从 ACCEL_XOUT_H 连续读14字节：AccXYZ(6) + Temp(2) + GyroXYZ(6) */
    mpu_read_regs(MPU_REG_ACCEL_XOUT_H, buf, 14);

    data->acc_x  = (int16_t)((buf[0]  << 8) | buf[1]);
    data->acc_y  = (int16_t)((buf[2]  << 8) | buf[3]);
    data->acc_z  = (int16_t)((buf[4]  << 8) | buf[5]);
    /* buf[6..7] 为温度，跳过 */
    data->gyro_x = (int16_t)((buf[8]  << 8) | buf[9]);
    data->gyro_y = (int16_t)((buf[10] << 8) | buf[11]);
    data->gyro_z = (int16_t)((buf[12] << 8) | buf[13]);
}
