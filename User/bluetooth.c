#include "bluetooth.h"
#include <stdio.h>
#include <string.h>

volatile uint8_t  bt_cmd         = BT_CMD_STOP;
volatile uint16_t bt_timeout_cnt = 0;

void BT_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
    RCC_PB1PeriphClockCmd(RCC_PB1Periph_USART2, ENABLE);

    /* PA2 TX 复用推挽 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA3 RX 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = 9600;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART2, &USART_InitStructure);
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART2, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void BT_SendAngle(float angle)
{
    char buf[16];
    int32_t val = (int32_t)(angle * 10.0f);
    int32_t abs_val = val < 0 ? -val : val;
    int len = snprintf(buf, sizeof(buf), "P:%c%03d.%d\r\n",
                       val < 0 ? '-' : '+', (int)(abs_val / 10), (int)(abs_val % 10));
    for (int i = 0; i < len; i++) {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, (uint8_t)buf[i]);
    }
}

/* 发送编码器速度：格式 "E:+100,-095\r\n" */
void BT_SendEncoder(int16_t left, int16_t right)
{
    char buf[20];
    int len = snprintf(buf, sizeof(buf), "E:%c%d,%c%d\r\n",
                       left  >= 0 ? '+' : '-', left  >= 0 ? left  : -left,
                       right >= 0 ? '+' : '-', right >= 0 ? right : -right);
    for (int i = 0; i < len; i++) {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, (uint8_t)buf[i]);
    }
}

void USART2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART2_IRQHandler(void)
{
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) {
        uint8_t ch = (uint8_t)USART_ReceiveData(USART2);
        /* 只接受有效指令字符 */
        if (ch == 'F' || ch == 'B' || ch == 'L' || ch == 'R' || ch == 'S' || ch == 'C') {
            bt_cmd = ch;
            bt_timeout_cnt = 0;
        }
    }
}
