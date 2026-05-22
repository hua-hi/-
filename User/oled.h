#ifndef __OLED_H
#define __OLED_H

#include "debug.h"

/* 软件I2C引脚定义，PB0=SCL，PB1=SDA */
#define OLED_SCL_GPIO   GPIOB
#define OLED_SDA_GPIO   GPIOB
#define OLED_SCL_PIN    GPIO_Pin_0
#define OLED_SDA_PIN    GPIO_Pin_1

/* SSD1315/SSD1306 I2C地址（SA0接GND时为0x3C） */
#define OLED_I2C_ADDR   0x3C

/* OLED分辨率 */
#define OLED_WIDTH      128
#define OLED_HEIGHT     64
#define OLED_PAGES      8   /* 64/8 */

/* 字体大小 */
#define OLED_FONT_W     8
#define OLED_FONT_H     16

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t x, uint8_t page, char ch);
void OLED_ShowString(uint8_t x, uint8_t page, const char *str);
void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, uint8_t len);

#endif
