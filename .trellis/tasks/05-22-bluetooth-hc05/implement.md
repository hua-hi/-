# 实施清单：HC-05 蓝牙双向通信

## 实施清单

1. [新建 `User/bluetooth.h`：声明 BT_Init()、BT_SendAngle(float angle)，extern volatile uint8_t bt_cmd，define 指令常量 BT_CMD_F/B/L/R/S, verify: 头文件无语法错误, review:true]

2. [新建 `User/bluetooth.c`：实现 BT_Init()（RCC使能USART2+GPIOA，PA2复用推挽输出，PA3浮空输入，USART2初始化9600/8N1，使能RXNE中断，NVIC配置），实现 BT_SendAngle()（sprintf格式化"P:%+06.1f\r\n"，逐字节发送），实现 USART2_IRQHandler（读DR存入bt_cmd，重置超时计数器）, verify: 编译无错误，中断向量名正确, review:true]

3. [修改 `User/main.c`：include bluetooth.h，BT_Init()加入初始化序列，主循环中每100ms调用BT_SendAngle(pitch_kf.angle)，读取bt_cmd显示到OLED第4行"CMD:X"，每轮循环递增超时计数器（10ms×50=500ms超时置bt_cmd='S'）, verify: 编译通过，OLED第4行显示CMD，手机收到角度数据, review:true]

## 关键代码参考

### USART2 初始化（CH32V203）
```c
RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
RCC_PB1PeriphClockCmd(RCC_PB1Periph_USART2, ENABLE);

/* PA2 复用推挽输出（TX） */
GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_2;
GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
GPIO_Init(GPIOA, &GPIO_InitStructure);

/* PA3 浮空输入（RX） */
GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_3;
GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
GPIO_Init(GPIOA, &GPIO_InitStructure);

USART_InitStructure.USART_BaudRate   = 9600;
USART_InitStructure.USART_WordLength = USART_WordLength_8b;
USART_InitStructure.USART_StopBits   = USART_StopBits_1;
USART_InitStructure.USART_Parity     = USART_Parity_No;
USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
USART_InitStructure.USART_Mode       = USART_Mode_Tx | USART_Mode_Rx;
USART_Init(USART2, &USART_InitStructure);
USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
USART_Cmd(USART2, ENABLE);
```

### NVIC 配置
```c
NVIC_InitStructure.NVIC_IRQChannel                   = USART2_IRQn;
NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
NVIC_Init(&NVIC_InitStructure);
```

### 中断处理
```c
void USART2_IRQHandler(void)
{
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) {
        bt_cmd = (uint8_t)USART_ReceiveData(USART2);
        bt_timeout = 0; /* 重置超时计数 */
    }
}
```

## 验证命令
- 编译：MounRiver Studio 构建无 error
- 功能：手机蓝牙串口助手连接 HC-05，收到 `P:+015.3` 格式数据
- 功能：发送单字符 `F`，OLED 第 4 行显示 `CMD:F`
- 功能：停止发送 500ms 后，OLED 显示 `CMD:S`

## 停止条件
- 编译报 USART2_IRQHandler 重复定义 → 检查 ch32l103_it.c 是否已有空实现，删掉或合并
- 手机收不到数据 → 检查 PA2/PA3 引脚方向，TX/RX 是否接反
- 收不到指令 → 检查中断使能和 NVIC 配置
