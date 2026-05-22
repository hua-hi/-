# PRD: HC-05 蓝牙双向通信

## Goal
通过 USART2（PA2=TX, PA3=RX）驱动 HC-05 蓝牙模块，实现双向通信：
- 上行：定时发送 Pitch 角度给手机
- 下行：接收手机发来的控制指令（前进/后退/左转/右转/停止）

## 硬件约束
- 芯片：CH32V203C8T6，RISC-V 144MHz
- 蓝牙模块：HC-05，默认波特率 9600
- 引脚：PA2=USART2_TX，PA3=USART2_RX
- HC-05 默认已配置好（无需 AT 指令初始化）

## Requirements

### 上行（CH32 → 手机）
1. 每 100ms 通过 USART2 发送一帧 Pitch 角度
2. 帧格式：`P:+015.3\r\n`（与 OLED 显示格式一致）

### 下行（手机 → CH32）
3. USART2 接收中断，解析单字节指令：
   - `'F'` 前进
   - `'B'` 后退
   - `'L'` 左转
   - `'R'` 右转
   - `'S'` 停止
4. 收到指令后存入全局变量 `bt_cmd`，供主循环或 PID 模块读取
5. 超过 500ms 未收到指令，`bt_cmd` 自动置 `'S'`（安全停止）

## OLED 显示
- 第 4 行（page 4）显示最近收到的指令，如 `CMD:F`

## Acceptance Criteria
- [ ] USART2 初始化成功，波特率 9600
- [ ] 手机蓝牙串口助手能收到 `P:±XXX.X` 格式数据，100ms 间隔
- [ ] 手机发送 `F`/`B`/`L`/`R`/`S`，OLED 第 4 行显示对应指令
- [ ] 500ms 无指令后 `bt_cmd` 自动变为 `'S'`
- [ ] 编译无 error，无 warning

## 文件规划
| 文件 | 操作 | 说明 |
|------|------|------|
| `User/bluetooth.h` | 新建 | USART2 初始化声明、bt_cmd 全局变量声明 |
| `User/bluetooth.c` | 新建 | USART2 初始化、发送函数、接收中断处理 |
| `User/main.c` | 修改 | 初始化蓝牙、主循环发送角度、读取 bt_cmd 显示 |

## Notes
- CH32V203 USART2 中断向量：`USART2_IRQHandler`
- 中断优先级：NVIC_PriorityGroup_1，PreemptionPriority=1，SubPriority=1
- 超时检测用主循环计数（每次循环 10ms，计数 50 次 = 500ms）
- bt_cmd 声明为 `volatile uint8_t`（中断和主循环共享）
