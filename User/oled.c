#include "oled.h"
#include "oledfont.h"

/* ---- 软件I2C底层 ---- */

#define SCL_H()  GPIO_SetBits(OLED_SCL_GPIO, OLED_SCL_PIN)
#define SCL_L()  GPIO_ResetBits(OLED_SCL_GPIO, OLED_SCL_PIN)
#define SDA_H()  GPIO_SetBits(OLED_SDA_GPIO, OLED_SDA_PIN)
#define SDA_L()  GPIO_ResetBits(OLED_SDA_GPIO, OLED_SDA_PIN)

static void i2c_delay(void)
{
    /* 简单延时，保证I2C时序 */
    uint8_t i = 10;
    while (i--);
}

static void i2c_start(void)
{
    SDA_H(); SCL_H(); i2c_delay();
    SDA_L(); i2c_delay();
    SCL_L(); i2c_delay();
}

static void i2c_stop(void)
{
    SDA_L(); SCL_H(); i2c_delay();
    SDA_H(); i2c_delay();
}

static void i2c_write_byte(uint8_t dat)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        if (dat & 0x80) SDA_H();
        else            SDA_L();
        dat <<= 1;
        i2c_delay();
        SCL_H(); i2c_delay();
        SCL_L(); i2c_delay();
    }
    /* 读取ACK（忽略，简化处理） */
    SDA_H();
    SCL_H(); i2c_delay();
    SCL_L(); i2c_delay();
}

/* ---- SSD1315 写命令/数据 ---- */

static void oled_write_cmd(uint8_t cmd)
{
    i2c_start();
    i2c_write_byte((OLED_I2C_ADDR << 1) | 0); /* 写地址 */
    i2c_write_byte(0x00);                       /* Co=0, D/C#=0 命令模式 */
    i2c_write_byte(cmd);
    i2c_stop();
}

static void oled_write_dat(uint8_t dat)
{
    i2c_start();
    i2c_write_byte((OLED_I2C_ADDR << 1) | 0); /* 写地址 */
    i2c_write_byte(0x40);                       /* Co=0, D/C#=1 数据模式 */
    i2c_write_byte(dat);
    i2c_stop();
}

/* ---- OLED初始化 ---- */

void OLED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOB, ENABLE);

    /* PB0/PB1 配置为推挽输出（软件I2C，无需外部上拉） */
    GPIO_InitStructure.GPIO_Pin   = OLED_SCL_PIN | OLED_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    SCL_H(); SDA_H();
    Delay_Ms(100); /* 等待OLED上电稳定 */

    /* SSD1315初始化序列（与SSD1306兼容） */
    oled_write_cmd(0xAE); /* 关闭显示 */
    oled_write_cmd(0x00); /* 设置低列地址 */
    oled_write_cmd(0x10); /* 设置高列地址 */
    oled_write_cmd(0x40); /* 设置起始行地址 */
    oled_write_cmd(0xB0); /* 设置页地址 */
    oled_write_cmd(0x81); /* 对比度设置 */
    oled_write_cmd(0xFF); /* 最大对比度 */
    oled_write_cmd(0xA1); /* 段重映射 */
    oled_write_cmd(0xA6); /* 正常显示模式 */
    oled_write_cmd(0xA8); /* 多路复用比 */
    oled_write_cmd(0x3F); /* 1/64 */
    oled_write_cmd(0xC8); /* COM扫描方向 */
    oled_write_cmd(0xD3); /* 显示偏移 */
    oled_write_cmd(0x00);
    oled_write_cmd(0xD5); /* 时钟分频/振荡频率 */
    oled_write_cmd(0x80);
    oled_write_cmd(0xD9); /* 预充电周期 */
    oled_write_cmd(0xF1);
    oled_write_cmd(0xDA); /* COM引脚硬件配置 */
    oled_write_cmd(0x12);
    oled_write_cmd(0xDB); /* VCOMH取消选择级别 */
    oled_write_cmd(0x40);
    oled_write_cmd(0x8D); /* 电荷泵 */
    oled_write_cmd(0x14); /* 启用电荷泵 */
    oled_write_cmd(0xAF); /* 开启显示 */

    OLED_Clear();
}

/* ---- 清屏 ---- */

void OLED_Clear(void)
{
    uint8_t page, col;
    for (page = 0; page < OLED_PAGES; page++) {
        oled_write_cmd(0xB0 | page); /* 设置页地址 */
        oled_write_cmd(0x00);        /* 列低位 */
        oled_write_cmd(0x10);        /* 列高位 */
        for (col = 0; col < OLED_WIDTH; col++) {
            oled_write_dat(0x00);
        }
    }
}

/* ---- 显示单个字符（8x16） ---- */
/* x: 列像素(0~120), page: 页地址(0~6)，占2页 */

void OLED_ShowChar(uint8_t x, uint8_t page, char ch)
{
    uint8_t i;
    uint8_t idx;

    /* 字符范围检查：仅显示 0x20(' ') ~ 0x7E('~') */
    if (ch < ' ' || ch > '~') {
        ch = ' ';
    }
    idx = (uint8_t)(ch - ' ');

    /* 页地址越界保护：8x16字体需要两页，page最大为 OLED_PAGES-2 */
    if (page >= (OLED_PAGES - 1u)) {
        return;
    }

    /* 写上半部分（第page页） */
    oled_write_cmd(0xB0 | page);
    oled_write_cmd(0x00 | (x & 0x0F));         /* 列低4位 */
    oled_write_cmd(0x10 | ((x >> 4) & 0x0F));  /* 列高4位 */
    for (i = 0; i < OLED_FONT_W; i++) {
        oled_write_dat(F8X16[idx][i]);
    }

    /* 写下半部分（第page+1页） */
    oled_write_cmd(0xB0 | (page + 1));
    oled_write_cmd(0x00 | (x & 0x0F));
    oled_write_cmd(0x10 | ((x >> 4) & 0x0F));
    for (i = 0; i < OLED_FONT_W; i++) {
        oled_write_dat(F8X16[idx][i + 8]);
    }
}

/* ---- 显示字符串 ---- */

void OLED_ShowString(uint8_t x, uint8_t page, const char *str)
{
    while (*str && x < OLED_WIDTH) {
        OLED_ShowChar(x, page, *str);
        x += OLED_FONT_W;
        str++;
    }
}

/* ---- 显示整数（len位，右对齐，不足高位补空格，负数最高位显示'-'） ---- */

void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, uint8_t len)
{
    char buf[12];
    uint8_t i;
    uint32_t abs_num;

    /* 限制 len 不超过 buf 容量（含终止符） */
    if (len >= (uint8_t)(sizeof(buf))) {
        len = (uint8_t)(sizeof(buf)) - 1u;
    }

    if (num < 0) {
        /* num == INT32_MIN 时 -num 溢出，用位转换规避 */
        abs_num = (uint32_t)(-(num + 1)) + 1u;
    } else {
        abs_num = (uint32_t)num;
    }

    /* 从右向左填数字 */
    for (i = len; i > 0u; i--) {
        buf[i - 1u] = (char)('0' + (abs_num % 10u));
        abs_num /= 10u;
    }
    buf[len] = '\0';

    /* 负数：最高位显示 '-'（仅当 len >= 2，保留至少一位数字） */
    if (num < 0 && len >= 2u) {
        buf[0] = '-';
    }

    OLED_ShowString(x, page, buf);
}
