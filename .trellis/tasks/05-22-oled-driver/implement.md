# 实施清单：OLED 驱动开发

## 实施清单

1. [创建 `User/oledfont.h`：内含 8×16 ASCII 字体数组（字符 0x20~0x7E）, verify: 文件存在且字体数组完整, review:true]

2. [创建 `User/oled.h`：声明 OLED_Init / OLED_Clear / OLED_ShowChar / OLED_ShowString / OLED_ShowNum 函数, verify: 头文件无语法错误，声明完整, review:true]

3. [创建 `User/oled.c`：实现软件 I2C（PB0=SCL, PB1=SDA，开漏+上拉）及 SSD1306 驱动，包含 Init/Clear/ShowChar/ShowString/ShowNum, verify: 编译无 error, review:true]

4. [修改 `User/main.c`：添加 OLED_Init() 调用和测试代码 OLED_ShowString(0,0,"Hello!") + OLED_ShowNum(0,2,1234,4), verify: 编译通过，烧录后 OLED 显示正确内容, review:true]

## 验证命令
- 编译：MounRiver Studio 构建，检查无 error/warning
- 烧录：WCHISPStudio 下载，观察 OLED 是否正确显示

## 停止条件
- 编译出现无法解决的 SDK 兼容性错误 → 回 PLAN 讨论 SDK 替换方案
- OLED 无响应（硬件问题）→ 记录并回 RESEARCH 排查引脚定义
