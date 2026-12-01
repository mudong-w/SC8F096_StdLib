# SC8F096 标准库全模块 API 详解手册

本手册逐一拆解 `SC8F096_StdLib` 全部 **16 个模块** 中的每一个函数与宏。每个接口均按以下固定结构展开：

1. **函数原型**
2. **干什么用**（大白话说明用途与调用时机）
3. **参数与返回值**（完整可选宏表格）
4. **底层寄存器展开**（带逐行中文注释的 C 代码）
5. **调用示例**

---

库内延时统一使用 `SC_DELAY_US(us)` 和 `SC_DELAY_MS(ms)`，参数为编译期常量。先在工程 CONFIG 设置 FCPU_DIV，再把 `inc/sc8f096_conf.h` 中的 `SC_FCPU_DIV` 设成相同的 2 或 4。`_XTAL_FREQ` 填延时执行时的系统主频，例如 16000000UL。改变 OSCCON 后，延时时长会按实际主频变化；需要可变毫秒数时使用 `SYS_DelayMs(ms)`。

**指针参数**　ADC 的三个测量函数、两路 UART 的读字节、I²C 的三个读接口和触摸采样都要求有效的输出指针。空指针返回 `SC_PARAM_ERR`，检查发生在转换、读 FIFO 或启动总线事务之前。两路 UART 的 `SendBuf`、`SendString` 收到空指针会直接返回。

`I2C_WriteByte` 的 `out_nack` 可为空。`PD_ReadRxPacket(NULL, 0, &len)` 可查询待收包长度。`RGB_SendUpTo10` 和 `RGB_SendStream` 遇到非零长度配空指针返回 `SC_PARAM_ERR`；零长度会发送 30 个零字节，可传空指针。

## 目录

1. [SYS：系统时钟、看门狗、复位源与休眠](#1-sys系统时钟看门狗复位源与休眠)
2. [GPIO：通用 I/O、上下拉、模拟与大电流](#2-gpio通用-io上下拉模拟与大电流)
3. [EXTI：外部中断与 PA/PB 电平变化中断](#3-exti外部中断与-papb-电平变化中断)
4. [TIM：TIMER0 / TIMER1 / TIMER2 定时器](#4-timtimer0--timer1--timer2-定时器)
5. [PWM：5 路 10 位 PWM 与互补死区](#5-pwm5-路-10-位-pwm-与互补死区)
6. [ADC：12 位模数转换与 VDD 反算](#6-adc12-位模数转换与-vdd-反算)
7. [EEPROM：程序 EEPROM 读写与 ROM 只读](#7-eeprom程序-eeprom-读写与-rom-只读)
8. [UART：USART0 & USART1 串口通信](#8-uartusart0--usart1-串口通信)
9. [I2C：硬件 I2C 主机与从机](#9-i2c硬件-i2c-主机与从机)
10. [CMP：比较器 CMP1 & CMP2 与 VDD 监测](#10-cmp比较器-cmp1--cmp2-与-vdd-监测)
11. [OPA：运算放大器与软件调零](#11-opa运算放大器与软件调零)
12. [LCD_LED：硬件 LCD(6×24) 与 LED(10×9 正反推)](#12-lcd_led硬件-lcd624-与-led109-正反推)
13. [RGB：单总线彩灯驱动](#13-rgb单总线彩灯驱动)
14. [TOUCH：15 路电容触摸采集](#14-touch15-路电容触摸采集)
15. [QC：快充 DP/DM 电压输出](#15-qc快充-dpdm-电压输出)
16. [PD：USB Type-C PD Sink 收发器](#16-pdusb-type-c-pd-sink-收发器)

---

## 1. SYS：系统时钟、看门狗、复位源与休眠

> 头文件：`inc/sc8f096_sys.h` ｜ 源文件：`src/sc8f096_sys.c`

---

### 1.1 `SYS_SetClock`

```c
void SYS_SetClock(uint8_t clk_sel);
```

- **干什么用**：设置芯片 CPU 与定时器的工作主频（上电默认是 4MHz，一般开机第一件事切到 16MHz）。不会影响当前看门狗的开关状态，也不会改变 PWM/ADC/UART/Touch 的 16MHz 时钟。
- **参数选择**：

| 参数 `clk_sel` 可选宏 | 实际主频 `FSYS` | 适用场景 |
|---|---|---|
| `SYS_CLK_16M` | 16 MHz | 常规全速运行（推荐） |
| `SYS_CLK_8M` | 8 MHz | 降频降功耗 |
| `SYS_CLK_4M` | 4 MHz | 芯片复位默认值 |
| `SYS_CLK_2M` / `1M` / `500K` / `250K` | 2M ~ 250kHz | 低速低功耗运行 |
| `SYS_CLK_32K_LSI` | 32 kHz | 切到内部低速 RC，超低运行电流 |

- **底层寄存器展开**：
```c
uint8_t swdt = OSCCON & 0x02U;            // 备份 Bit1(SWDTEN)，不误改看门狗状态
OSCCON = (clk_sel & 0x70U) | swdt;        // 写入 Bit6~4(IRCF<2:0>)
```
- **示例**：`SYS_SetClock(SYS_CLK_16M);`

---

### 1.2 `SYS_WDT_Config`

```c
uint8_t SYS_WDT_Config(uint8_t sw_enable, uint8_t div_sel);
```

- **干什么用**：软件开启/关闭看门狗，并安全地把片内预分频器分配给 WDT、设定溢出超时时间（防止程序跑飞死机）。
- **参数选择**：

| 参数 | 可选值 | 说明 |
|---|---|---|
| `sw_enable` | `1U` / `0U` | `1`=开启 WDT；`0`=关闭 WDT（**仅当 CONFIG `WDT=DISABLE` 时 `0` 才有效**） |
| `div_sel` | `WDT_DIV_1` ~ `WDT_DIV_128` | 溢出时间 = `16ms × 分频`（若 CONFIG `WDT_DIV=ENABLE`，再 `×3`）：<br>`DIV_1`=16ms、`DIV_2`=32ms、`DIV_4`=64ms、`DIV_8`=128ms(默认)、<br>`DIV_16`=256ms、`DIV_32`=512ms、`DIV_64`=1.024s、`DIV_128`=2.048s |

在主循环初始化阶段调用。返回 `SC_OK` 表示配置已应用。启用时分频值超出 0～7 返回 `SC_PARAM_ERR`。只有库通过 `TIM0_Init` 申请了多倍分频，WDT 再申请多倍分频才返回 `SC_BUSY`。启动代码只写过 `OPTION_REG=0` 时，WDT 可以接管：按手册 8.2.4 清 TMR0、喂狗、先写 PSA=1 和最大分频，再写目标分频并开启 SWDTEN。直接操作寄存器的业务需自行协调归属。WDT 仅请求基础周期时可与 Timer0 分频共存。

以约 256 ms 的 WDT 和 1:1 的 Timer0 同时工作为例：

```c
SYS_WDT_Config(1U, WDT_DIV_16);
TIM0_Init(TIM0_CLK_FCPU, TIM0_DIV_1, 0U, 0U);
```

如果业务随后需要 Timer0 的 1:64 分频，先显式调用 `SYS_WDT_Config(1U, WDT_DIV_1)` 释放分频器，再调用 `TIM0_Init(..., TIM0_DIV_64, ...)`。反向切换时，继续计时可把 Timer0 改成 `TIM0_DIV_1`，结束使用则调用 `TIM0_DeInit()`。只清 `T0IE` 也可能是在轮询计数，库会保留 Timer0 的申请。重新初始化 Timer0 会装入新的初值，调用者应检查两个配置函数的返回码。软件关闭 WDT 也会释放库的分频申请，CONFIG 强制使能的 WDT 仍会运行。

---

### 1.3 `SYS_WDT_Disable`

```c
void SYS_WDT_Disable(void);
```

- **干什么用**：快捷关闭软件看门狗（前提：CONFIG `WDT` 必须选 `DISABLE`）。
- **底层寄存器展开**：
```c
(void)SYS_WDT_Config(0U, WDT_DIV_1);
```

---

### 1.4 `SYS_GetResetReason`

```c
uint8_t SYS_GetResetReason(void);
```

- **干什么用**：判断芯片本次启动是因为上电、看门狗异常复位，还是休眠唤醒。启动诊断应在 `main()` 第一次喂狗前读取；喂狗会把 `TO`、`PD` 都置 1。调用过 `SYS_EnterSleep` 后，函数返回最近一次休眠返回时保存的快照，多次读取结果一致。
- **返回值**：
  - `SYS_RST_POR`(0)：正常上电复位（`TO=1, PD=1`）
  - `SYS_RST_WDT_RUN`(1)：运行时看门狗超时复位（`TO=0, PD=1`）
  - `SYS_RST_WDT_SLEEP`(2)：休眠时看门狗唤醒/复位（`TO=0, PD=0`）
  - `SYS_RST_WAKE_INT`(3)：休眠时中断唤醒（`TO=1, PD=0`）
  - `SYS_SLEEP_SKIPPED`(4)：进入休眠前已有使能的中断待决，SLEEP 被当作 NOP。

---

### 1.5 `SYS_DisableAllPeripherals`

```c
void SYS_DisableAllPeripherals(void);
```

- **干什么用**：一键关闭芯片内部所有模拟和数字外设（ADC、比较器、PWM、触摸、QC、CC/PD、运放、RGB、LCD/LED 含 COMEN/SEGEN、I2C、串口 `TXSTA/RCSTA`、Timer1/2），**并同步清空 `INTCON/PIE1/PIR1/PIE2/PIR2` 全部中断使能与残留标志**，专门用于进入低功耗休眠前，防止外设偷电或残留中断标志导致休眠瞬间被唤醒。
调用后会释放 Timer0 的库内分频申请，唤醒后可直接给 WDT 申请分频。若还需使用原 Timer0 周期，请重新调用 `TIM0_Init`。单独清 `T0IE` 只屏蔽中断，仍保留原申请。

- **底层寄存器展开**：先清 `INTCON/PIE1/PIR1/PIE2/PIR2 = 0`，再将上述外设控制/使能寄存器全部写 `0`。

---

### 1.6 `SYS_EnterSleep`

```c
void SYS_EnterSleep(uint8_t disable_wdt);
```

- **干什么用**：让芯片执行 `SLEEP` 指令进入低功耗休眠（典型静态电流 1.8~3µA），等待外部中断/电平变化/WDT/LSE 定时器唤醒，唤醒后从下一条语句继续执行。
- **参数选择**：`disable_wdt` = `1U` 休眠前关 WDT（最低功耗），`0U` 保持原 WDT 状态。传入 `1U` 后，唤醒或跳过休眠时 `SWDTEN` 均保持 0，库释放软件 WDT 的分频申请。需要重新启用时由应用调用 `SYS_WDT_Config(1U, div_sel)` 并检查返回值。CONFIG 强制使能时，软件清零不能关闭硬件看门狗。
- **调用示例**：
```c
uint8_t reason;
SYS_EnterSleep(0U);
reason = SYS_GetResetReason();
```
函数保存 GIE 并暂时禁止中断派发，保留已配置的唤醒源。唤醒后先保存 TO/PD，再喂狗并恢复原来的 GIE。已使能的唤醒源在 GIE=0 时也能唤醒芯片。

---

### 1.7 `SYS_DelayMs` 与系统快捷宏

| 接口 | 干什么用 | 底层展开 |
|---|---|---|
| `SYS_DelayMs(ms)` | 毫秒级阻塞延时（支持 1~65535ms，期间自动喂狗；由 `_XTAL_FREQ` 与 `SC_FCPU_DIV` 共同标定） | 循环调用 `CLRWDT(); SC_DELAY_MS(1);` |
| `SYS_FeedWDT()` | 喂狗（主循环定期调用） | `CLRWDT()` |
| `SYS_EnableGIE()` / `SYS_DisableGIE()` | 开/关总中断（关中断带确认循环，防临界区被抢占） | `GIE = 1;` / `while(GIE) GIE = 0;` |
| `SYS_EnablePEIE()` / `SYS_DisablePEIE()` | 开/关外设中断总允许（PIE1/PIE2 中断必备） | `PEIE = 1;` / `PEIE = 0;` |
| `SYS_EnableAllInt()` | 同时开启外设中断与总中断 | `PEIE = 1; GIE = 1;` |

---

## 2. GPIO：通用 I/O、上下拉、模拟与大电流

> 头文件：`inc/sc8f096_gpio.h` ｜ 源文件：`src/sc8f096_gpio.c`

---

### 2.1 `GPIO_InitAllDefault`

```c
void GPIO_InitAllDefault(void);
```

- **干什么用**：上电一键把全部 30 个 I/O 整理成最安全的初始状态：关闭 `RC2/RC3` 默认的 5.1kΩ 下拉、全部设为数字口、关闭所有上下拉和中断、全部输出低电平（防止未用脚高阻悬空导致耗电和抗干扰变差）。
- **底层寄存器展开**：
```c
CC0CON = 0; CC1CON = 0;                                   // 关 RC2/RC3 默认 5.1K 下拉
ANSEL0 = 0; ANSEL1 = 0; ANSEL2 = 0; ANSEL3 = 0;           // 全设为数字口
WPUA = 0; WPDA = 0; WPUB = 0; WPDB = 0; WPUC = 0; WPUD = 0;
IOCA = 0; IOCB = 0;
PORTA = 0; PORTB = 0; PORTC = 0; PORTD = 0;               // 先写低电平防毛刺
TRISA = 0; TRISB = 0; TRISC = 0; TRISD = 0;               // 再切输出态
```

---

### 2.2 `GPIO_SetMode`

```c
void GPIO_SetMode(uint8_t port, uint8_t pin_mask, uint8_t dir, uint8_t pull, uint8_t analog);
```

- **干什么用**：把指定端口的 1 个或多个引脚配置为 **推挽输出**、**浮空/上拉/下拉输入** 或 **模拟输入（ADC/CMP/OPA）**，内部自动按安全顺序操作 `ANSEL`、`WPU`、`WPD`、`TRIS`，避免配冲突。
- **参数选择**：

| 参数 | 可选宏 | 说明 |
|---|---|---|
| `port` | `GPIO_PORTA` / `PORTB` / `PORTC` / `PORTD` | 端口编号（PORTC 仅低 6 位 RC0~5 有效） |
| `pin_mask` | `GPIO_PIN_0` ~ `GPIO_PIN_7`、`GPIO_PIN_ALL` | 引脚掩码，可按位或组合，如 `GPIO_PIN_0 \| GPIO_PIN_1` |
| `dir` | `GPIO_DIR_OUT`(0) / `GPIO_DIR_IN`(1) | 推挽输出 / 输入 |
| `pull` | `GPIO_PULL_NONE` / `GPIO_PULL_UP` / `GPIO_PULL_DOWN` | 仅数字输入态有效；**PORTC/D 无内部下拉** |
| `analog` | `GPIO_MODE_DIGITAL`(0) / `GPIO_MODE_ANALOG`(1) | 选 `ANALOG` 时自动设为输入 + 模拟态 + 断开上下拉 |

- **底层寄存器展开（以 PORTB 为例）**：
```c
if (analog == GPIO_MODE_ANALOG) {
    WPUB &= ~pin_mask; WPDB &= ~pin_mask;   // 关上下拉
    ANSEL1 |= pin_mask;                     // 设为模拟输入
    TRISB  |= pin_mask;                     // 方向设为输入
} else {
    ANSEL1 &= ~pin_mask;                    // 设为数字口
    if (dir == GPIO_DIR_IN) {
        TRISB |= pin_mask;
        WPUB &= ~pin_mask; WPDB &= ~pin_mask;
        if (pull == GPIO_PULL_UP)        WPUB |= pin_mask;
        else if (pull == GPIO_PULL_DOWN) WPDB |= pin_mask;
    } else {
        WPUB &= ~pin_mask; WPDB &= ~pin_mask;
        TRISB &= ~pin_mask;                 // 推挽输出
    }
}
```
- **示例**：
```c
GPIO_SetMode(GPIO_PORTD, GPIO_PIN_6, GPIO_DIR_OUT, GPIO_PULL_NONE, GPIO_MODE_DIGITAL); // RD6 输出
GPIO_SetMode(GPIO_PORTB, GPIO_PIN_2, GPIO_DIR_IN,  GPIO_PULL_UP,   GPIO_MODE_DIGITAL); // RB2 上拉输入
GPIO_SetMode(GPIO_PORTB, GPIO_PIN_7, GPIO_DIR_IN,  GPIO_PULL_NONE, GPIO_MODE_ANALOG);  // RB7 模拟输入
```

---

### 2.3 `GPIO_Write` / `GPIO_Toggle` / `GPIO_ReadPort` / `GPIO_ReadPin`

```c
void    GPIO_Write(uint8_t port, uint8_t pin_mask, uint8_t level);
void    GPIO_Toggle(uint8_t port, uint8_t pin_mask);
uint8_t GPIO_ReadPort(uint8_t port);
uint8_t GPIO_ReadPin(uint8_t port, uint8_t pin_mask);
```

- **干什么用**：
  - `GPIO_Write`：将指定引脚输出高（`level=1`）或低（`level=0`）。
  - `GPIO_Toggle`：翻转指定引脚输出电平（常用于 LED 闪烁）。
  - `GPIO_ReadPort`：读取整个端口 8 位当前电平值。
  - `GPIO_ReadPin`：读取单个引脚电平，返回 `1`（高）或 `0`（低）（已扁平化直读 `PORTx`，不再嵌套调用 `GPIO_ReadPort`，节省 1 级硬件堆栈）。
- **零开销宏替代**（在中断或高频翻转/读取时推荐直接用宏，不占函数调用栈）：
  - `GPIO_SetHighA/B/C/D(mask)` → `PORTx |= mask;`
  - `GPIO_SetLowA/B/C/D(mask)` → `PORTx &= ~mask;`
  - `GPIO_ToggleA/B/C/D(mask)` → `PORTx ^= mask;`
  - `GPIO_ReadA/B/C/D(mask)` → `((PORTx & mask) ? 1U : 0U)`
  - `GPIO_DisableCCPullDown()` → `CC0CON = 0; CC1CON = 0;`
- **RMW 提醒**：SC8F096 无独立输出锁存器 `LATx`，若同一端口同时存在主循环输出脚与中断翻转输出脚，操作 `PORTx` 时建议短时关中断保护或使用软件影子变量。

---

### 2.4 `GPIO_ConfigLedPinHighCurrent`

```c
void GPIO_ConfigLedPinHighCurrent(uint8_t rb_mask, uint8_t rc01_mask, uint8_t cur_level);
```

- **干什么用**：当你**不使用硬件 LED/LCD 扫描**，但又想让 `RB0~7`（LED0~7）或 `RC0~1`（LED8~9）输出高电平大电流（普通 IO 拉电流只有 20mA，开启后可调 0~30mA 或 45mA）时调用。
- **参数选择**：
  - `rb_mask`：`RB0~RB7` 要开大电流的位掩码（写入 `SEGEN1`）。
  - `rc01_mask`：`RC0~RC1` 要开大电流的位掩码（写入 `COMEN<1:0>`）。
  - `cur_level`：`0`~`30` 对应 `0mA`~`30mA`（1mA 步进），`31`（`GPIO_HCUR_45MA`）对应 `45mA`。
- **底层寄存器展开**：
```c
LCDEN  = 0;                                                     // 必须关闭 LCD/LED 模块
LEDEN  = 0;
SEGEN1 = rb_mask;                                               // 打开 RB0~7 LED 功能
COMEN  = (COMEN & 0xFCU) | (rc01_mask & 0x03U);                 // 打开 RC0~1 LED 功能
SEGEN3 = (SEGEN3 & 0x07U) | ((cur_level & 0x1FU) << 3);         // 选定拉电流档位
```

---

## 3. EXTI：外部中断与 PA/PB 电平变化中断

> 头文件：`inc/sc8f096_exti.h` ｜ 源文件：`src/sc8f096_exti.c`

---

### 3.1 `EXTI_INT_Init` 与 `EXTI_INT_Enable`

```c
void EXTI_INT_Init(uint8_t edge, uint8_t enable_int);
void EXTI_INT_Enable(uint8_t enable);
```

- **干什么用**：配置专用外部中断引脚 `INT`（物理引脚在 `RA0` 还是 `RB0` 由 CONFIG `INT_PORT_SEL` 决定），支持边沿触发中断及休眠唤醒。调用前请先用 `GPIO_SetMode` 把该脚设为数字输入。
- **参数选择**：
  - `edge`：`EXTI_EDGE_FALLING`(0，下降沿触发) / `EXTI_EDGE_RISING`(1，上升沿触发)。
  - `enable_int`：`1U` 立即允许中断，`0U` 暂不使能。
- **底层寄存器展开**：
```c
INTE   = 0;
INTEDG = (edge == EXTI_EDGE_RISING) ? 1 : 0;   // OPTION_REG.6
INTF   = 0;                                    // 清历史标志
if (enable_int) { INTE = 1; }                  // INTCON.4
```

---

### 3.2 `EXTI_PA_Init` / `EXTI_PB_Init` / `Disable`

```c
void EXTI_PA_Init(uint8_t pin_mask, uint8_t enable_int);
void EXTI_PB_Init(uint8_t pin_mask, uint8_t enable_int);
void EXTI_PA_Disable(void);
void EXTI_PB_Disable(void);
```

- **干什么用**：配置 `PORTA` 或 `PORTB` 上任意一个/多个引脚的**电平变化中断**（上升沿、下降沿都会触发，非常适合作按键唤醒休眠）。函数会自动将目标脚切为数字输入、锁存初始电平并清标志。
- **参数选择**：
  - `pin_mask`：需要监控电平变化的引脚掩码（如 `GPIO_PIN_0 | GPIO_PIN_3`）。
  - `enable_int`：`1U` 开启中断使能（PA 会自动开启 `PEIE = 1`），`0U` 仅配置不使能。
- **底层寄存器展开（以 `EXTI_PA_Init` 为例）**：
```c
RAIE    = 0;
ANSEL0 &= ~pin_mask;       // 确保为数字口，否则恒读 0 永不触发
TRISA  |= pin_mask;        // 设为输入
IOCA    = pin_mask;        // 使能对应脚电平变化检测
volatile uint8_t d = PORTA;// 关键！读一次 PORTA 锁存基准电平
RAIF    = 0;               // 清标志
if (enable_int) {
    PEIE = 1;              // PORTA 属于 PIE1 外设中断，必须开 PEIE
    RAIE = 1;
}
```
- **中断里清标志必须用的宏**：
  - `EXTI_ClearIntFlag()` → `INTF = 0;`
  - `EXTI_ClearPAFlag()` → 先读一次 `PORTA` 解除不匹配，再 `RAIF = 0;`
  - `EXTI_ClearPBFlag()` → 先读一次 `PORTB` 解除不匹配，再 `RBIF = 0;`

---

## 4. TIM：TIMER0 / TIMER1 / TIMER2 定时器

> 头文件：`inc/sc8f096_tim.h` ｜ 源文件：`src/sc8f096_tim.c`

---

### 4.1 `TIM0_Init` 与 `TIM0_Reload`

```c
uint8_t TIM0_Init(uint8_t clk_src, uint8_t div_sel, uint8_t init_val, uint8_t enable_int);
void TIM0_Reload(uint8_t init_val);
void TIM0_DeInit(void);
```

- **干什么用**：配置 8 位递增定时器/计数器 `TIMER0`（计满 `0xFF -> 0x00` 溢出产生 `T0IF` 中断）。因为不会自动重载，中断里需要调用 `TIM0_Reload(init_val)` 补写初值。
- **周期公式**：$T = \frac{(256 - \text{init\_val}) \times \text{分频}}{F_{\text{CLK}}}$
- **参数选择**：

| 参数 | 可选宏 | 说明 |
|---|---|---|
| `clk_src` | `TIM0_CLK_FCPU`<br>`TIM0_CLK_T0CKI_RISE` / `FALL`<br>`TIM0_CLK_LSE` | 内部指令时钟 `FCPU`（16MHz/4T 时为 4MHz）<br>外部 `T0CKI(RB3)` 上升沿/下降沿计数<br>外部 32.768kHz 晶振（**仅此模式支持休眠唤醒**） |
| `div_sel` | `TIM0_DIV_2` ~ `TIM0_DIV_256`<br>`TIM0_DIV_1` | 分配预分频器给 TMR0（`PSA=0`）<br>`DIV_1` 会把预分频器让给 WDT（`PSA=1`），TMR0 旁路 1:1 |
| `init_val` | `0` ~ `255` | 计数初值（例如 4MHz、1:2 分频、`init_val=6` → `(256-6)×2/4M = 125us`） |
| `enable_int` | `1U` / `0U` | 是否开启 `T0IE` 中断 |

- **调用示例**：
```c
/* 在初始化阶段检查分频器是否可用。 */
uint8_t rc = TIM0_Init(TIM0_CLK_FCPU, TIM0_DIV_64, 0U, 1U);
if (rc == SC_BUSY) { /* 保持现有配置，或显式重配 WDT 后重试 */ }
```
`TIM0_DeInit()` 关闭 Timer0 溢出中断、清 T0IF 并释放库分频申请；硬件可继续计数，下一次 WDT 接管可清 TMR0。

`TIM0_DIV_1` 会保留已分配给 WDT 的分频值。有效配置返回 `SC_OK`，无效的分频参数返回 `SC_PARAM_ERR`。外部直接写 `OPTION_REG` 时需自行协调归属。

- **`TIM0_Reload(init_val)` 展开**：`TMR0 += init_val;`（用 `+=` 而不是 `=`，可自动补偿进中断期间已流失的计数）。

---

### 4.2 `TIM1_Init` / `TIM1_ConfigGate` / `TIM1_SetCount` / `TIM1_ReloadAdd` / `TIM1_GetCount`

```c
void     TIM1_Init(uint8_t clk_src, uint8_t div_sel, uint16_t init_val, uint8_t enable_int);
void     TIM1_ConfigGate(uint8_t gate_en, uint8_t active_high);
void     TIM1_SetCount(uint16_t val);
void     TIM1_ReloadAdd(uint16_t init_val);
uint16_t TIM1_GetCount(void);
```

- **干什么用**：
  - `TIM1_Init`：配置 16 位递增定时器 `TIMER1`（从 `init_val` 计到 `0xFFFF -> 0x0000` 溢出），精度高、定时跨度大，且支持 32.768kHz 外部晶振异步休眠唤醒。
  - `TIM1_ConfigGate`：开启 `T1G(RB7)` 引脚硬件门控（可用来精确测量外部脉冲的高/低电平宽度）。
  - `TIM1_SetCount`：先停表再写 16 位计数值再恢复运行（防读写冲突）。
  - `TIM1_ReloadAdd`：中断内安全叠加重载 16 位初值（**已修正官方 Demo 未处理低字节溢出进位的 Bug**）。
  - `TIM1_GetCount`：连读两次高字节防翻转，安全读取当前 16 位计数值。
- **周期公式**：$T = \frac{(65536 - \text{init\_val}) \times \text{分频}}{F_{\text{CLK}}}$
- **参数选择**：
  - `clk_src`：`TIM1_CLK_FSYS`（**注意是系统时钟 `FSYS` 如 16MHz，不是 `FSYS/4`**）、`TIM1_CLK_T1CKI_SYNC`、`TIM1_CLK_T1CKI_ASYNC`、`TIM1_CLK_LSE_ASYNC`（开启 `T1OSCEN`，`RB0/RB1` 自动转模拟输入）。
  - `div_sel`：`TIM1_DIV_1` / `DIV_2` / `DIV_4` / `DIV_8`。
  - `init_val`：`0` ~ `65535`。
选择 `TIM1_CLK_LSE_ASYNC` 时，初始化先开晶振，停表等待 `TIM1_LSE_STARTUP_MS` 毫秒，再开始计数。默认等待 1000 ms，期间喂狗，适合在主循环初始化时调用。实际起振时间随晶体、负载、电压和温度而变，需按板级实测设置。

- **`TIM1_ReloadAdd` 底层展开**：
```c
uint8_t was_on = TMR1ON;
TMR1ON = 0;                                            // 短停计时，防硬件自增进位竞态
uint16_t sum_lo = (uint16_t)TMR1L + (init_val & 0xFFU);
uint8_t high_add = (uint8_t)(init_val >> 8);
if (sum_lo > 0xFFU) { high_add++; }                    // 纯软件 16 位算进位，零竞态
TMR1L  = (uint8_t)(sum_lo & 0xFFU);
TMR1H  = (uint8_t)(TMR1H + high_add);
TMR1ON = was_on;
```

---

### 4.3 `TIM2_Init`（最推荐用来做系统节拍）

```c
void TIM2_Init(uint8_t clk_src, uint8_t pre_div, uint8_t post_div_1_to_16, uint8_t pr2_val, uint8_t enable_int);
```

- **干什么用**：配置 8 位**硬件自动重载**定时器 `TIMER2`（`TMR2` 计到等于 `PR2` 自动清 0，中断里无需软件重载，完全零误差累计），同时支持外部 32.768kHz `LSE` 休眠唤醒。
- **周期公式**：$T = \frac{(\text{pr2\_val} + 1) \times \text{pre\_div} \times \text{post\_div}}{F_{\text{CLK}}}$
- **参数选择**：
  - `clk_src`：`TIM2_CLK_FSYS_DIV4`（16MHz 时为 4MHz）或 `TIM2_CLK_LSE_DIV4`（32.768kHz/4 = 8.192kHz，休眠可唤醒）。
  - `pre_div`：`TIM2_PRE_1` / `TIM2_PRE_4` / `TIM2_PRE_16`。
  - `post_div_1_to_16`：`1` ~ `16`（匹配这么多次才触发 1 次中断）。`16U` 和 `TIM2_POST(16)` 均代表 1:16；直接写 T2CON 位域时须自行使用减一编码。
  - `pr2_val`：`0` ~ `255`。
- **底层寄存器展开**：
```c
TMR2IE = 0; T2CON = 0;
PR2    = pr2_val;
T2CON  = (clk_src & 0x80U) | ((post_div_1_to_16 - 1U) << 3) | 0x04U | (pre_div & 0x03U);
TMR2 = 0; TMR2IF = 0;   // 启动后才能写 TMR2
if (enable_int) { PEIE = 1; TMR2IE = 1; }
```
- **示例**：
  - 1ms 节拍（16MHz）：`TIM2_Init(TIM2_CLK_FSYS_DIV4, TIM2_PRE_16, 1U, 249U, 1U);`
  - 0.5s 休眠唤醒（32.768kHz LSE）：`TIM2_Init(TIM2_CLK_LSE_DIV4, TIM2_PRE_16, 2U, 127U, 1U);`

---

### 4.4 `TIM2_GetTick`

`uint16_t TIM2_GetTick(void)` 由工程的 `sc8f096_it.c` 提供。它保存 GIE、短暂关中断，完整读取 16 位计数后恢复 GIE。每次 Timer2 中断累加 1，示例配置下单位为 ms，65536 ms 回绕。业务用 `(uint16_t)(now - last)` 计算间隔，并在一个回绕周期内检查。使用自定义 ISR 时需保留计数与快照实现。EEPROM 写入等长时间屏蔽中断的操作可能合并多个硬件事件。

## 5. PWM：5 路 10 位 PWM 与互补死区

> 头文件：`inc/sc8f096_pwm.h` ｜ 源文件：`src/sc8f096_pwm.c`  
> **核心特性**：时钟恒用 16MHz `FHSI`（不受 `OSCCON` 影响）；`PWM0~3` 共用 1 个 10 位周期，`PWM4` 独享 1 个 10 位周期；周期与脉宽公式均带 `+1`。

---

### 5.1 `PWM_InitBase`

```c
void PWM_InitBase(uint8_t group, uint8_t clk_div, uint16_t period_0_to_3, uint16_t period_4);
```

- **干什么用**：初始化 PWM 的引脚输出分组、基础分频时钟，以及 `PWM0~3` 共用周期和 `PWM4` 独立周期（此时各通道先保持关闭，等你设好占空比再 `PWM_Start`）。
- **周期计算公式**：$T = (\text{period} + 1) \times \frac{\text{clk\_div}}{16\,\text{MHz}}$
- **参数选择**：

| 参数 | 可选值 | 说明 |
|---|---|---|
| `group` | `PWM_GROUP_A` (RA0~RA4)<br>`PWM_GROUP_B` (RA0~2, RB2, RB1)<br>`PWM_GROUP_C` (RA5, RB7~RB4)<br>`PWM_GROUP_D` (RB0/1/3/4/2 或 RD0~4) | 选择 5 路 PWM 映射到哪组引脚<br>（D 组在 RB 还是 RD 由 CONFIG `PWMD_PORT_SEL` 决定） |
| `clk_div` | `PWM_CLK_DIV1` ~ `PWM_CLK_DIV128` | `16MHz / 分频`：`DIV1`=16M、`DIV2`=8M、`DIV4`=4M、`DIV8`=2M、<br>`DIV16`=1M、`DIV32`=500k、`DIV64`=250k、`DIV128`=125k |
| `period_0_to_3` | `0` ~ `1023` | `PWM0~PWM3` 的 10 位周期值 |
| `period_4` | `0` ~ `1023` | `PWM4` 的独立 10 位周期值 |

- **底层寄存器展开**：
```c
PWMCON0 = clk_div & 0xE0U;                            // 设分频，先关闭 PWM0~4
PWMCON1 = (PWMCON1 & 0x3FU) | (group & 0xC0U);        // 设引脚分组 PWMIO_SEL
PWMCON2 = 0;                                          // 默认全部正向输出
PWMTH   = (PWMTH & 0x30U)
        | ((period_0_to_3 >> 8) & 0x03U)              // PWMT<9:8>
        | (((period_4 >> 8) & 0x03U) << 2);           // PWM4T<9:8>
PWMTL   = period_0_to_3 & 0xFFU;
PWMT4L  = period_4 & 0xFFU;
PWMIF   = 0;
```

---

### 5.2 `PWM_SetPeriod03` 与 `PWM_SetPeriod4`

```c
void PWM_SetPeriod03(uint16_t period_10bit);
void PWM_SetPeriod4(uint16_t period_10bit);
```

- **干什么用**：运行过程中动态变频（改 `PWM0~3` 或 `PWM4` 的 10 位周期，新值在当前周期结束后硬件自动锁存生效，无毛刺）。
- **底层寄存器展开**：先更新 `PWMTH` 对应高 2 位，再写 `PWMTL` 或 `PWMT4L` 低 8 位。

---

### 5.3 `PWM_SetDuty`

```c
void PWM_SetDuty(uint8_t ch, uint16_t duty_10bit);
```

- **干什么用**：设置指定通道的 10 位占空比。硬件要求**必须先写高 2 位、再写低 8 位才能触发锁存**，函数内部严格按此顺序处理，彻底避免占空比错乱或毛刺。
- **占空比公式**：$\text{占空比} = \frac{\text{duty\_10bit} + 1}{\text{period} + 1}$（注意：**写 `0` 仍有 1 拍窄脉冲**，想输出彻底 0% 常低请调用 `PWM_Stop` 并把引脚拉低；`duty >= period` 时为 100% 常高）。
- **参数选择**：`ch` 选 `PWM_CH0` ~ `PWM_CH4`；`duty_10bit` 范围 `0` ~ `1023`。
- **底层寄存器展开（以 `PWM_CH0` 为例）**：
```c
PWMDH  = (PWMDH & 0xFCU) | ((duty_10bit >> 8) & 0x03U); // 1. 先写高 2 位到缓存
PWMD0L = duty_10bit & 0xFFU;                            // 2. 再写低 8 位，触发 10 位整体锁存
```

---

### 5.4 `PWM_SetPolarity`

```c
void PWM_SetPolarity(uint8_t invert_mask);
```

- **干什么用**：单独设置哪几路 PWM 反向输出（低电平有效），比如驱动低有效 LED 或 P-MOS。
- **参数选择**：`PWM_MASK_CH0` ~ `PWM_MASK_CH4` 按位或（对应位为 `1` 表示反向，`0` 表示正常）。
- **底层寄存器展开**：`PWMCON2 = invert_mask & 0x1FU;`

---

### 5.5 `PWM_ConfigDeadTime`

```c
void PWM_ConfigDeadTime(uint8_t dt_div, uint8_t en_01, uint8_t dt01_6bit, uint8_t en_23, uint8_t dt23_6bit);
```

- **干什么用**：开启半桥/推挽驱动常用的**互补输出 + 硬件死区延时**功能，防止上下管直通烧管。开启后 `PWM0` 与 `PWM1` 自动互补（以 `PWM0` 占空比为准），`PWM2` 与 `PWM3` 自动互补（以 `PWM2` 占空比为准）。
- **死区时间公式**：$t_d = (\text{dt} + 1) \times \frac{\text{dt\_div}}{16\,\text{MHz}}$
- **参数选择**：
  - `dt_div`：`PWM_DT_DIV1`(62.5ns/步) / `DIV2`(125ns/步) / `DIV4`(250ns/步) / `DIV8`(500ns/步)。
  - `en_01` / `en_23`：`1U` 开启该对互补死区，`0U` 关闭。
  - `dt01_6bit` / `dt23_6bit`：`0` ~ `63`（例如 `DIV4` + `dt=3` → `(3+1)×250ns = 1us` 死区）。
- **底层寄存器展开**：写 `PWM01DT`、`PWM23DT`，并置位 `PWMCON1` 中的 `PWM0DTEN`/`PWM2DTEN`/`DT_DIV`。

---

### 5.6 `PWM_Start` / `PWM_Stop` / `PWM_EnableInt`

```c
void PWM_Start(uint8_t ch_mask);
void PWM_Stop(uint8_t ch_mask);
void PWM_EnableInt(uint8_t enable);
```

- **干什么用**：
  - `PWM_Start(ch_mask)`：开启指定通道输出（置位 `PWMCON0<4:0>`；开启后需将对应引脚 `TRIS` 设为 `0` 输出）。
  - `PWM_Stop(ch_mask)`：关闭指定通道（清零 `PWMCON0<4:0>`，引脚立刻恢复为普通 `PORTx` 电平输出）。
  - `PWM_EnableInt(enable)`：开关 `PWM0~3` 周期结束中断（**注意：`PWM4` 硬件无中断**）。
- **完整示例（RA0 输出 16kHz 50% 方波）**：
```c
PWM_InitBase(PWM_GROUP_A, PWM_CLK_DIV4, 249U, 249U); // 4MHz / 250 = 16kHz
PWM_SetDuty(PWM_CH0, 124U);                          // (124+1)/250 = 50%
PWM_Start(PWM_MASK_CH0);
GPIO_SetMode(GPIO_PORTA, GPIO_PIN_0, GPIO_DIR_OUT, GPIO_PULL_NONE, GPIO_MODE_DIGITAL);
```

---

## 6. ADC：12 位模数转换与 VDD 反算

> 头文件：`inc/sc8f096_adc.h` ｜ 源文件：`src/sc8f096_adc.c`  
> **核心提醒**：采样外部引脚前，先用 `GPIO_SetMode(..., GPIO_MODE_ANALOG)` 将引脚设为模拟输入。

---

### 6.1 `ADC_Init` 与 `ADC_DeInit`

```c
void ADC_Init(uint8_t clk_div, uint8_t vref_sel);
void ADC_DeInit(void);
```

- **干什么用**：
  - `ADC_Init`：给 ADC 模块上电、选定默认参考源和转换时钟，并自动等待内部电路稳定（切内部 LDO 自动延时 120µs，普通上电延时 30µs）。
  - `ADC_DeInit`：彻底关断 ADC（`ADCON0=0; ADCON1=0;`），休眠前必调以省电。
- **参数选择（务必按芯片供电电压 VDD 匹配分频）**：

| 参数 | 可选宏 | 选型规则（手册 14.2.5 硬性要求） |
|---|---|---|
| `clk_div` | `ADC_CLK_DIV16` (1MHz)<br>`ADC_CLK_DIV32` (500kHz)<br>`ADC_CLK_DIV64` (250kHz)<br>`ADC_CLK_DIV128` (125kHz) | `VREF=VDD` 且 VDD=4.0~5.5V → 可选 `DIV16` 及以上<br>`VREF=VDD` 且 VDD=2.7~4.0V → 至少 `DIV32`<br>`VREF=LDO 3.0V/2.4V` 且 VDD=3.3~4.0V → 至少 `DIV64`<br>`VREF=LDO 2.0V` 且 VDD=2.7~4.0V → 至少 `DIV128` |
| `vref_sel` | `ADC_VREF_VDD`<br>`ADC_VREF_LDO_2V0`<br>`ADC_VREF_LDO_2V4`<br>`ADC_VREF_LDO_3V0` | 外部供电 VDD 作满量程参考（最高 12 位精度）<br>内部 LDO 2.0V / 2.4V / 3.0V 参考<br>（注：用内部 LDO 时有效精度约 8 位，建议输入电压 <1V） |

- **底层寄存器展开**：
```c
uint8_t old_ref = ADCON1 & 0x07U;
vref_sel &= 0x07U;
ADCON1 = vref_sel;
if ((vref_sel & 0x04U) && old_ref != vref_sel) {
    SC_DELAY_US(120);  // 进入 LDO 或更换 LDO 档位
}
ADCON0 = (clk_div & 0xC0U) | 0x01U; // ADON = 1
SC_DELAY_US(30);
```

---

### 6.2 `ADC_ReadRaw12`

```c
uint8_t ADC_ReadRaw12(uint8_t ch, uint8_t clk_div, uint8_t vref_sel, uint16_t *out_val);
```

- **干什么用**：对指定通道执行**单次 12 位采样**（范围 `0 ~ 4095`）。已内联参考源切换逻辑节省 1 级硬件堆栈；若此前 `ADON=0`（如超时复位或刚关断后重启），自动补足 `>=25µs` 稳定延时；转换完成后按 `clk_div` 自动等待 `>=2 TAD`（2/4/8/16µs），满足手册连续采样间隔要求；内置超时保护返回 `SC_TIMEOUT`。
- **参数与返回值**：
  - `ch`：`0` ~ `29`（对应 `AN0 ~ AN29`）、`ADC_CH_OPA`(30，内部运放输出)、`ADC_CH_BG_1V2`(31，内部 1.2V 基准)。
  - `out_val`：输出地址，结果范围为 `0 ~ 4095`。
  - 返回值：`SC_OK`(0) 成功，`SC_TIMEOUT`(2) 超时，输出指针为空时返回 `SC_PARAM_ERR`(4)。
- **底层寄存器展开**：
```c
/* 1. 内联切换参考源（进入 LDO 或更换其档位时等 120us，不增加调用栈深） */
CHS4   = (ch & 0x10U) ? 1 : 0;                           // 通道第 5 位在 ADCON1.6
uint8_t was_on = ADON;
ADCON0 = (clk_div & 0xC0U) | ((ch & 0x0FU) << 2) | 0x01U;// 不与 GODONE 同指令
if (!was_on) SC_DELAY_US(25); else SC_DELAY_US(2);         // 首次/重启 ADON 补足 >20us
GODONE = 1;                                              // 启动转换
while (GODONE) { /* 每 2us 检测一次，最多等 500us */ }
*out_val = ((uint16_t)ADRESH << 4) | (ADRESL >> 4);      // 拼出完整 12 位结果
/* 2. 按 clk_div 补足 >=2 TAD 间隔（DIV16:2us / DIV32:4us / DIV64:8us / DIV128:16us） */
```

---

### 6.3 `ADC_ReadAvg12`

```c
uint8_t ADC_ReadAvg12(uint8_t ch, uint8_t clk_div, uint8_t vref_sel, uint16_t *out_val);
```

- **干什么用**：对指定通道**连续采样 10 次，去掉 1 个最大值和 1 个最小值，取中间 8 次平均值**（极有效滤除电源毛刺与抖动，日常采样首选此函数）。
- **示例**：
```c
uint16_t ad_val;
if (ADC_ReadAvg12(15U, ADC_CLK_DIV32, ADC_VREF_VDD, &ad_val) == SC_OK) {
    /* ad_val 为 AN15(RB7) 的 12 位平滑结果 */
}
```

---

### 6.4 `ADC_MeasureVddMv`

```c
uint8_t ADC_MeasureVddMv(uint8_t clk_div, uint16_t *out_mv);
```

- **干什么用**：不需要任何外部分压电阻，直接利用芯片内部高精度 **1.2V Bandgap 基准电压** 反算当前单片机真实的 `VDD` 供电电压（单位：**毫伏 mV**，如 3.3V 返回约 `3300`），常用于电池电量检测或欠压报警。
- **计算原理**：以 `VDD` 作参考采 `ADC_CH_BG_1V2(31)`，则 $\text{VDD(mV)} = \frac{4096 \times 1200}{\text{AD}_{\text{BG}}} = \frac{4915200}{\text{AD}_{\text{BG}}}$。
- **示例**：`uint16_t vdd_mv; ADC_MeasureVddMv(ADC_CLK_DIV32, &vdd_mv);`

---

## 7. EEPROM：程序 EEPROM 读写与 ROM 只读

> 头文件：`inc/sc8f096_eeprom.h` ｜ 源文件：`src/sc8f096_eeprom.c`  
> **容量**：EEPROM 共 **256 字（16 位/字，地址 `0x00~0xFF`）**，可擦写约 1 万次；ROM 共 **8K 字（地址 `0x0000~0x1FFF`）**，运行中只读。  
> **并发提醒**：EEPROM/ROM 读写接口非可重入，**禁止在中断服务函数中调用**，以免破坏 `EEADR`/`EEPGD` 寄存器状态。

---

### 7.1 `EE_ReadWord`

```c
uint16_t EE_ReadWord(uint8_t addr);
```

- **干什么用**：从程序 EEPROM 指定地址读出 1 个 16 位数据（掉电不丢失的参数）。
- **参数与返回值**：`addr` 范围 `0x00` ~ `0xFF`；返回读出的 16 位无符号整数（出厂未写过的单元为 `0xFFFF`）。
- **底层寄存器展开**：
```c
EEADR = addr;
EEPGD = 0;         // 0 = 选择 256 字程序 EEPROM
RD    = 1;         // 启动读
NOP();             // 硬件强要求：RD=1 后必须跟 2 条 NOP
NOP();
return ((uint16_t)EEDATH << 8) | EEDAT;
```

---

### 7.2 `EE_WriteWord` 与 `EE_WriteWordVerify`

```c
uint8_t EE_WriteWord(uint8_t addr, uint16_t val);
uint8_t EE_WriteWordVerify(uint8_t addr, uint16_t val);
```

- **干什么用**：
  - `EE_WriteWord`：将 1 个 16 位数据写入 EEPROM 指定地址（硬件自动先擦后写），自动保存并关闭全局中断、走 `0x55/0xAA` 解锁序列、写完恢复中断。
  - `EE_WriteWordVerify`：写完后立刻回读比对，**工程中强烈推荐用这个**，确保掉电存储 100% 可靠。
- **注意事项**：写操作要求 **VDD = 2.5V ~ 5.5V**；单字写入期间 **CPU 会暂停约 4.6ms**（写前芯片自动清 WDT）。
- **底层寄存器展开**：
```c
EEADR = addr; EEDAT = val & 0xFFU; EEDATH = val >> 8;
EEPGD = 0; WREN = 1;
uint8_t gie_bak = GIE;
while (GIE) { GIE = 0; }      // 必须关总中断，防解锁序列被打断
EECON2 = 0x55U;               // 解锁密钥 1
EECON2 = 0xAAU;               // 解锁密钥 2
WR     = 1;                   // 启动写入（CPU 在此停顿约 4.6ms）
NOP(); NOP(); CLRWDT();
WREN   = 0;                   // 立刻关写使能防误写
if (gie_bak) { GIE = 1; }     // 恢复中断
return WRERR ? SC_ERR : SC_OK;
```

---

### 7.3 `ROM_ReadWord` 与 `ROM_ReadLowByte`

```c
uint16_t ROM_ReadWord(uint16_t rom_addr);
uint8_t  ROM_ReadLowByte(uint16_t rom_addr);
```

- **干什么用**：读取 8K 程序存储器（ROM）中的固定数据。比如烧录器写入的滚码、或者代码里用 `const unsigned char sn @ 0x700 = 0x5A;` 固定的只读常量（`const char` 存在 16 位指令的低 8 位，直接用 `ROM_ReadLowByte(0x0700)` 读）。
- **参数**：`rom_addr` 范围 `0x0000` ~ `0x1FFF`。
- **底层寄存器展开**：
```c
EEADR  = rom_addr & 0xFFU;
EEADRH = (rom_addr >> 8) & 0x1FU;
EEPGD  = 1;                   // 1 = 选择 8K 程序 ROM（只读）
RD     = 1;
NOP(); NOP();
/* ROM_ReadLowByte 返回 EEDAT；ROM_ReadWord 返回 (EEDATH<<8)|EEDAT */
```

---

## 8. UART：USART0 & USART1 串口通信

> 头文件：`inc/sc8f096_uart.h` ｜ 源文件：`src/sc8f096_uart.c`  
> **说明**：`UART0_*` 与 `UART1_*` 接口完全对称（下方以 UART0 为例）。串口引脚映射由 CONFIG 的 `USART0_PORT_SEL` / `USART1_PORT_SEL` 决定。

---

### 8.1 `UART0_InitAsync` 与 `UART0_DeInit`

```c
void UART0_InitAsync(uint8_t spbrg_val, uint8_t en_rx_int);
void UART0_DeInit(void);
```

- **干什么用**：把 USART0 初始化为标准的 **8 位数据、无校验、1 停止位** 异步全双工串口（发+收同时开启），并按需开启接收中断；`DeInit` 用于关闭串口省电。
- **参数选择（16MHz `FHSI` 恒定不变，不受 `OSCCON` 影响）**：

| 参数 `spbrg_val` 预设宏 | 寄存器值 | 实际波特率 | 误差 |
|---|---|---|---|
| `UART_BRG_4800` | `207` | 4808 bps | +0.16% |
| `UART_BRG_9600` | **`103`** | 9615 bps | +0.16%（最常用） |
| `UART_BRG_14400` | `68` | 14493 bps | +0.64% |
| `UART_BRG_19200` | `51` | 19231 bps | +0.16% |
| `UART_BRG_38400` | `25` | 38462 bps | +0.16% |
| `UART_BRG_57600` | `16` | 58824 bps | +2.12% |
| `UART_BRG_115200` | `8` | 111111 bps | -3.55%（8 位 BRG 极限） |

- **底层寄存器展开**：
```c
RC0IE = 0; TX0IE = 0; RCSTA0 = 0; TXSTA0 = 0;
SPBRG0 = spbrg_val;
TXSTA0 = 0x20U;          // TXEN0=1(开TX), SYNC0=0(异步), 8位
RCSTA0 = 0x90U;          // SPEN0=1(开串口接管引脚), CREN0=1(开连续RX)
#if SC_UART0_RX_QUEUE_SIZE
if (en_rx_int) { PEIE = 1; RC0IE = 1; }
#endif
```

---

`UART_CALC_BRG(baud)` 供常量初始化使用，对 1 MHz / baud 的分频数四舍五入，再减一，超范围钳位到 0 或 255。例如 `UART_CALC_BRG(115200UL) == 8U`。变量或外部输入使用 `uint8_t UART_TryCalcBRG(uint32_t baud, uint8_t *out_brg)`，整数目标范围 3907～1000000 bps；超范围或空指针返回 `SC_PARAM_ERR` 并保持输出原值，成功返回 `SC_OK`。两路 USART 共用这套换算。

### 8.2 `UART0_SendByte` / `UART0_SendBuf` / `UART0_SendString`

```c
void UART0_SendByte(uint8_t dat);
void UART0_SendBuf(const uint8_t *buf, uint8_t len);
void UART0_SendString(const char *str);
```

- **干什么用**：阻塞发送单字节、定长二进制数组（如通信协议帧）、或以 `\0` 结尾的调试字符串。内置 `SPEN/TXEN` 使能检查与 `UART_TX_TIMEOUT`(60000 次) 超时退出，防止串口未开启时“死等 + 喂狗”导致整机死锁。
- **底层寄存器展开**：
```c
if ((!SPEN0) || (!TXEN0)) return;                        // 串口未使能直接返回，防死锁
timeout = UART_TX_TIMEOUT;
while (!TRMT0) { CLRWDT(); if (--timeout == 0) return; } // 等上一次移位寄存器发空
TXREG0 = dat;                                            // 装入待发字节
timeout = UART_TX_TIMEOUT;
while (!TRMT0) { CLRWDT(); if (--timeout == 0) return; } // 等本字节彻底发完
```

---

### 8.3 `UART0_ReadByte` 与 `UART0_ClearOverrun`

```c
uint8_t UART0_ReadByte(uint8_t *out_dat);
void    UART0_ClearOverrun(void);
```

- **干什么用**：
  - `UART0_ReadByte`：非阻塞查询接收 1 字节。有数据就读出存入 `*out_dat` 并返回 `SC_OK`，没数据立刻返回 `SC_ERR`；若硬件 2 字节 FIFO 溢出了会自动恢复接收。两路 ReadByte 若输出为空，均直接返回 `SC_PARAM_ERR` 并保留 FIFO 数据。
  - `UART0_ClearOverrun`：当串口来不及读导致 `OERR0=1` 锁死接收器时，通过 `CREN0 = 0; NOP(); CREN0 = 1;` 复位接收器恢复通信。

---

### 8.4 UART0 中断接收队列

```c
uint8_t dat;
UART0_InitAsync(UART_BRG_9600, 1U);
SYS_EnableAllInt();
/* 主循环内 */
if (UART0_ReadBuffered(&dat) == SC_OK) { UART0_SendByte(dat); }
if (UART0_TakeRxOverflow()) { /* 有字节丢失，例如丢弃当前协议帧并重新同步 */ }
```

在 `sc8f096_conf.h` 设置 `SC_UART0_RX_QUEUE_SIZE=N`。支持 0、2、4、8、16、32、64，默认 16。N>0 时队列可存 N−1 字节，静态 RAM 为 N+3 字节。队满时保留旧字节，丢弃新字节。队满或硬件 OERR 会置溢出标志，调用 `UART0_TakeRxOverflow()` 可读出并清除。重新初始化会清空队列和标志。`UART0_ReadBuffered(dat)` 按顺序取字节，空队列返回 `SC_BUSY`，空指针返回 `SC_PARAM_ERR`。

| USART0 使用方式 | 初始化和读法 |
|---|---|
| 软件队列 | N>0，调用 `UART0_InitAsync(brg, 1U)` 并开启 GIE，主循环用 `UART0_ReadBuffered`。 |
| 轮询 | 任意 N，调用 `UART0_InitAsync(brg, 0U)`，主循环用 `UART0_ReadByte`。随库示例在 N=0 时选此方式。 |
| 自定义接收中断 | N=0，调用 `UART0_InitAsync(brg, 1U)` 并开启 GIE。库开启 RC0IE、PEIE，省去队列、三个状态字节及队列 API。模板读走字节并恢复 OERR0，应用可在该分支保存数据。 |

USART1 默认 ISR 与无队列的 USART0 一样，每次先读一次 `RCREGx`，再在 `OERRx=1` 时复位 `CRENx` 恢复接收。模板默认丢弃读出的字节。应用若要在溢出时保留 FIFO 中两个已收到的字节，应在复位前依据 `RCxIF` 最多读取两次，逐字节保存（芯片手册 §12.1.2.5）。同一路 UART 只选一个 FIFO 消费者。

## 9. I2C：硬件 I2C 主机与从机

> 头文件：`inc/sc8f096_i2c.h` ｜ 源文件：`src/sc8f096_i2c.c`  
> **硬件前提**：SCL/SDA 位置（RB0/RB1、RA1/RA0 或 RC1/RC0）由 CONFIG `IIC_PORT_SEL` 决定；使能前**必须将 SCL/SDA 对应 `TRIS` 设为 `1`（输入态）**，且外部接上拉电阻。

---

### 9.1 `I2C_MasterInit` 与 `I2C_DeInit`

```c
void I2C_MasterInit(uint8_t iicadd_brg);
void I2C_DeInit(void);
```

- **干什么用**：将片上 I2C 初始化为主机模式（去读写外挂传感器、外部 EEPROM、OLED 等）；`DeInit` 关闭模块恢复普通 IO。
- **速率公式**：$F_{\text{IIC}} = \frac{F_{\text{CPU}}}{\text{iicadd\_brg} + 4}$
- **参数 `iicadd_brg` 选择（以 16MHz/4T 即 `FCPU=4MHz` 为例）**：
  - `36U` → **100 kHz**（标准模式，最稳）
  - `6U` → **400 kHz**（快速模式）
- **底层寄存器展开**：
```c
IICIE = 0; BCLIE = 0; IICCON = 0; IICCON2 = 0;
IICADD = iicadd_brg;
IICIF  = 0; BCLIF = 0;
IICCON = 0x20U;          // IICEN=1(使能并强制开漏), IICM=00(主控模式)
```

---

### 9.2 主机底层原子时序：`I2C_Start` / `I2C_Restart` / `I2C_Stop` / `I2C_WriteByte` / `I2C_ReadByte`

```c
uint8_t I2C_Start(void);
uint8_t I2C_Restart(void);
uint8_t I2C_Stop(void);
uint8_t I2C_WriteByte(uint8_t dat, uint8_t *out_nack);
uint8_t I2C_ReadByte(uint8_t send_nack, uint8_t *out_dat);
```

- **干什么用**：给需要自定义复杂 I2C 协议的场合使用的底层原语，每一步均通过内联宏带 `I2C_WAIT_TIMEOUT`(2000 次) 超时保护并内置 `CLRWDT()`（既不卡死整机也不会在短周期 WDT 下误复位，且将 `MasterReadReg/WriteReg/ReadMulti` 最大栈深压至 **2 级**）：
  - `I2C_Start`：发起始信号（置 `SEN=1` 等 `IICIF`）。
  - `I2C_Restart`：发重复起始信号（置 `RSEN=1` 等 `IICIF`，读操作切换方向必用）。
  - `I2C_Stop`：发停止信号释放总线（置 `PEN=1` 等 `IICIF`）。
  - `I2C_WriteByte`：发 1 字节并回读从机是否应答（`*out_nack = 0` 收到 ACK，`1` 收到 NACK，不需要可传 `0`）。
  - `I2C_ReadByte`：收 1 字节并回发应答位（`send_nack = 0` 回 ACK 继续读，`1` 回 NACK 结束读）。

---

### 9.3 主机便捷读写：`I2C_MasterWriteReg` / `I2C_MasterReadReg` / `I2C_MasterReadMulti`

```c
uint8_t I2C_MasterWriteReg(uint8_t dev_addr8, uint8_t reg_addr, uint8_t dat);
uint8_t I2C_MasterReadReg(uint8_t dev_addr8, uint8_t reg_addr, uint8_t *out_dat);
uint8_t I2C_MasterReadMulti(uint8_t dev_addr8, uint8_t reg_addr, uint8_t *buf, uint8_t len);
```

- **干什么用**：90% 的 I2C 传感器/AT24C02 都是“器件地址 + 寄存器地址 + 数据”格式，直接调这 3 个函数一步到位，内部自动处理 Start/Restart/ACK/NACK/Stop 及出错保护。
- **参数选择**：
  - `dev_addr8`：**8 位器件地址**（7 位地址左移 1 位，例如 AT24C02 填 `0xA0`，函数内部自动把最低位设 0 写 / 设 1 读）。
  - `reg_addr`：从机内部寄存器地址。
  - `buf` / `len`：连续读取的接收数组及字节数（最后一个字节自动回 NACK）。读寄存器的目标地址必填，多字节长度须大于 0，否则返回 `SC_PARAM_ERR`。
- **示例**：
```c
uint8_t val;
I2C_MasterWriteReg(0xA0U, 0x10U, 0x55U);       // 往 0xA0 的 0x10 寄存器写 0x55
I2C_MasterReadReg(0xA0U, 0x10U, &val);         // 从 0xA0 的 0x10 寄存器读回 1 字节
```

---

### 9.4 从机模式：`I2C_SlaveInit` / `I2C_SlaveSetMask` / `I2C_SlaveReleaseClk`

```c
void I2C_SlaveInit(uint8_t addr8, uint8_t timeout_sel, uint8_t en_sp_int, uint8_t en_gc);
void I2C_SlaveSetMask(uint8_t mask);
/* 宏：I2C_SlaveReleaseClk() -> IICCKP = 1; */
```

- **干什么用**：
  - `I2C_SlaveInit`：让 SC8F096 作为 I2C 从机等待外部主机访问，自动开启 `IICIE` 中断与从机时钟延长（防止 CPU 处理慢丢失字节）。
  - `I2C_SlaveSetMask`：设置地址屏蔽掩码（可让同一从机响应多个地址；内部自动通过 `IICM=11` 切换写 `IICMSK` 再还原）。
  - `I2C_SlaveReleaseClk()`：在 I2C 中断里收/发完 `IICBUF` 后**必须调用一次**，把被硬件拉低的 SCL 线释放，通信才能继续下一字节。
- **参数选择**：
  - `addr8`：本机 8 位从机地址（最低位忽略，如 `0xA0`）。
  - `timeout_sel`：`I2C_SLAVE_TO_OFF`(关) / `16MS` / `32MS` / `64MS`（防外部主机异常卡死总线）。
  - `en_sp_int`：`0`=仅地址/数据收发进中断；`1`=起停信号也进中断。
  - 随库 ISR 是一字节回读示例。上电首次读返回 `0xFF`；主机写一个数据字节后，再读会返回最近的写入值。地址字节用于清 BF，主机连续读时每次 ACK 装载下一字节。发生溢出/写冲突会清错，所有处理路径均释放 SCL。自定义寄存器协议应替换模板中的读写业务逻辑。
  - `en_gc`：`1`=响应广播呼叫地址 `0x00`，`0`=忽略广播。

---

## 10. CMP：比较器 CMP1 & CMP2 与 VDD 监测

> 头文件：`inc/sc8f096_cmp.h` ｜ 源文件：`src/sc8f096_cmp.c`  
> **说明**：`CMP1_*` 与 `CMP2_*` 接口完全对称；两者中断均支持**休眠唤醒**。

---

### 10.1 `CMP1_Init` 与 `CMP1_DeInit`

```c
void CMP1_Init(uint8_t pos_sel, uint8_t neg_sel, uint8_t out_en, uint8_t out_inv,
               uint8_t an_en, uint8_t rbias_lvds, uint8_t int_edge, uint8_t enable_int);
void CMP1_DeInit(void);
```

- **干什么用**：全功能配置比较器（外部模拟电压比较、过流/过压保护、硬件方波整形或带内部基准的电压比较）。函数内部在打开 `CMP1EN` 后会**自动延时 15µs 再清中断标志**，严格避免刚上电瞬间的误中断。
- **参数选择**：

| 参数 | 可选宏 | 说明 |
|---|---|---|
| `pos_sel` | `CMP_POS_VR` / `CMP_POS_PIN` | 正端选内部 VDD 分压 `VR1`，或外部引脚 `CMP1_+(RB1)` / `CMP2_+(RA1)` |
| `neg_sel` | `CMP_NEG_PIN0`~`PIN3`<br>`CMP_NEG_VR` / `CMP_NEG_BG_1V2` | 负端选外部 `CMPx_0-~3-` 引脚、内部 VDD 分压、或内部 `1.2V` 基准 |
| `out_en` | `1U` / `0U` | `1`=将比较结果硬件直接输出到 `CMP1_O(RB0)` / `CMP2_O(RA0)`（需设输出） |
| `out_inv` | `1U` / `0U` | `1`=输出引脚电平取反，`0`=正常 |
| `an_en` | `1U` / `0U` | `1`=自动将选中的比较器引脚置为模拟输入（降功耗） |
| `rbias_lvds` | `0x00~0x3F` 或 `CMP_VDD_xxx` | 内部电阻分压档位（不用 `VR` 时填 `0U`） |
| `int_edge` | `CMP_INT_RISING` / `CMP_INT_FALLING` | 比较结果上升沿或下降沿触发中断 |
| `enable_int` | `1U` / `0U` | `1`=自动开 `PEIE` 与 `CMP1IE` |

- **底层寄存器展开**：
```c
CMP1IE   = 0; CMP1CON0 = 0;
CMP1CON1 = (int_edge & 0x80U) | (an_en ? 0x40U : 0U) | (rbias_lvds & 0x3FU);
CMP1CON0 = 0x80U | (pos_sel & 0x40U) | (neg_sel & 0x38U)
         | (out_inv ? 0x04U : 0U) | (out_en ? 0x01U : 0U);
SC_DELAY_US(15);   // 手册 13.3.4 要求使能后延时 >=10us 待输出稳定
CMP1IF = 0;
if (enable_int) { PEIE = 1; CMP1IE = 1; }
```

---

### 10.2 `CMP1_InitVddMonitor`（最常用的低电监测快捷函数）

```c
void CMP1_InitVddMonitor(uint8_t vdd_threshold, uint8_t int_edge, uint8_t enable_int);
```

- **干什么用**：一键把比较器配成**芯片电源 VDD 掉电/欠压监测器**（正端接内部 VDD 分压、负端接内部 1.2V 基准，不占用任何外部引脚！当 VDD 跌破设定阈值时 `CMP1OUT` 从 `1` 变 `0`，触发下降沿中断，可用于紧急存 EEPROM）。
- **参数 `vdd_threshold` 预设宏**：
  `CMP_VDD_4V80`、`4V27`、`4V00`、`3V60`、`3V20`、`3V00`、`2V74`、`2V56`、`2V40`、`2V22`、`2V00`。
- **示例**：
```c
CMP1_InitVddMonitor(CMP_VDD_3V00, CMP_INT_FALLING, 1U); // VDD 跌破 3.0V 立刻进中断
```
- **快捷宏**：`CMP1_GetOutput()`（读 `CMP1OUT`）、`CMP1_ClearFlag()`（清 `CMP1IF`）。

---

## 11. OPA：运算放大器与软件调零

> 头文件：`inc/sc8f096_opa.h` ｜ 源文件：`src/sc8f096_opa.c`  
> **固定引脚**：正端 `OPA_P = RA4`、负端 `OPA_S = RA5`、输出 `OPA_O = RA3`。

---

### 11.1 `OPA_Init` 与 `OPA_DeInit`

```c
void OPA_Init(uint8_t out_to_pin, uint8_t out_to_adc30, uint8_t enable_filter);
void OPA_DeInit(void);
```

- **干什么用**：开启片内运放（常用于电流采样电阻微小压差放大、传感器信号放大）。函数会自动把 `RA4/RA5`（及 `RA3`）设为模拟输入态（手册 19.1.2 特别要求：即使从 `OPA_O(RA3)` 输出，该脚 `TRIS` 也必须为 `1`）。
- **参数选择**：
  - `out_to_pin`：`1U`=运放输出接到外部引脚 `RA3`（配外部反馈电阻构成比例放大必选 `1`），`0U`=不接引脚。
  - `out_to_adc30`：`1U`=运放输出在片内直连 **ADC 通道 30**（无需外部飞线就能用 `ADC_ReadAvg12(ADC_CH_OPA, ...)` 采样放大后的信号）。
  - `enable_filter`：`1U`=开启运放输出内部低通滤波，`0U`=关闭。
- **底层寄存器展开**：
```c
TRISA |= 0x30U; ANSEL0 |= 0x30U;                    // RA4/RA5 设模拟输入
if (out_to_pin) { TRISA |= 0x08U; ANSEL0 |= 0x08U; }// RA3(OPA_O) 也须设输入态
OPACOFM = 0;                                        // 正常模式
OPACON  = 0x80U | (out_to_pin ? 0x40U : 0U)
        | (out_to_adc30 ? 0x10U : 0U) | (enable_filter ? 0x01U : 0U);
```

---

### 11.2 `OPA_CalibrateOffset`

```c
uint8_t OPA_CalibrateOffset(uint8_t use_pos_input);
```

- **干什么用**：当对微小信号精度要求极高时，执行软件自动**失调电压调零**（平时出厂已带默认校准值，一般直接用 `OPA_Init` 即可，不必每次调零）。
- **参数与返回值**：
  - `use_pos_input`：`1U`=调零时内部短接到正端 `OPA_P`（不可悬空），`0U`=短接到负端 `OPA_S`（不可悬空）。
  - 返回值：找到并写入 `OPAADJ<4:0>` 的最佳调零值（`0 ~ 31`）。
- **底层寄存器展开**：置 `OPACOFM=1` 进入调零模式 → `OPAADJ` 从 `0` 扫到 `31`（每步延时 200µs 检测 `OPADOUT` 翻转点）→ 翻转后清 `OPACOFM=0` 锁存该值并切回正常模式。

---

## 12. LCD_LED：硬件 LCD(6×24) 与 LED(10×9 正反推)

> 头文件：`inc/sc8f096_lcd_led.h` ｜ 源文件：`src/sc8f096_lcd_led.c`  
> **互斥提示**：LCD 与 LED 共用内部控制器，同一时间只能开启其中一种。

---

### 12.1 LCD 模式：`LCD_Init` / `LCD_WriteSeg` / `LCD_ClearAll` / `LCD_DeInit`

```c
void LCD_Init(uint8_t com_sel, uint8_t clk_div_0_to_7, uint8_t clk_src,
              uint8_t bias, uint8_t res_sel, uint8_t fc_time,
              uint8_t com_mask, uint8_t seg0_mask, uint8_t seg1_mask, uint8_t seg2_mask);
void LCD_WriteSeg(uint8_t seg_idx, uint8_t com_bits_6bit);
void LCD_ClearAll(void);
void LCD_DeInit(void);
```

- **干什么用**：
  - `LCD_Init`：一键启动硬件段码 LCD 屏（最大 6COM × 24SEG），启动后芯片硬件自动输出交流扫描波形，CPU 无需操心刷屏（甚至支持在休眠态下用 32kHz 时钟继续点屏）。函数会自动将用到的 COM/SEG 脚设 `TRIS=1`，若用到 `RC2/RC3` 自动关闭 `CC0_RD/CC1_RD`。
  - `LCD_WriteSeg`：修改第 `seg_idx`（`0 ~ 23`）根 SEG 线上 6 个 COM 对应的亮灭状态（`com_bits_6bit` 的 Bit0~5 分别对应 COM0~COM5，`1` 亮 `0` 灭）。
  - `LCD_ClearAll` / `LCD_DeInit`：清屏 / 关闭 LCD。
- **参数选择**：
  - `com_sel`：`LCD_COM_2` ~ `LCD_COM_6`。
  - `clk_div_0_to_7`：`0`~`7`（建议使帧频 = 扫描频率 ÷ COM 数落在 60~120Hz，例如 HSI 16MHz 下 `4COM` 选 `4` 即 `16M/16384/4 ≈ 244Hz` 或 `5` 即 `122Hz`）。
  - `clk_src`：`LCDLED_CLK_HSI`（常规）/ `LCDLED_CLK_LSI` 或 `LSE`（休眠点屏必选）。
  - `bias`：`LCD_BIAS_1_2`(1/2 偏置) / `LCD_BIAS_1_3`(1/3 偏置，看 LCD 屏规格书)。
  - `res_sel`：`LCD_RES_10K` / `50K`（常规显示对比度好）或 `200K_FC` / `900K_FC`（低功耗休眠自动快充）。
  - `fc_time`：`LCD_FC_1_8` / `1_16` / `1_32` / `1_64`（快充时长；`clk_div <= 3` 时勿选 `1_32`/`1_64`）。
  - `com_mask` / `seg0~2_mask`：`COM0~5`(RC0~5)、`SEG0~7`(RA0~7)、`SEG8~15`(RB0~7)、`SEG16~23`(RD0~7) 使能掩码。

---

### 12.2 LED 正反推模式：`LED_Init` / `LED_SetCurrent` / `LED_WriteRow` / `LED_ReadRow` / `LED_ClearAll` / `LED_DeInit`

```c
void     LED_Init(uint8_t com_sel, uint8_t clk_div_0_to_7, uint8_t clk_src,
                  uint8_t rb_led0_7_mask, uint8_t rc_led8_9_mask, uint8_t cur_level_0_to_31);
void     LED_SetCurrent(uint8_t cur_level_0_to_31);
void     LED_WriteRow(uint8_t row_0_to_9, uint16_t data_9bit);
uint16_t LED_ReadRow(uint8_t row_0_to_9);
void     LED_ClearAll(void);
void     LED_DeInit(void);
```

- **干什么用**：
  - `LED_Init`：开启硬件**正反推 LED 点阵/数码管驱动**（最多 10 根脚 `LED0~7=RB0~7, LED8~9=RC0~1` 驱动 10×9 = 90 颗 LED），硬件自动恒流扫描，完全省去限流电阻和软件定时器刷屏。**内部先清空 10 行显存再置位 `LEDEN=1`，彻底消除上电瞬间随机乱码闪烁**（且已内联清零循环，不增加堆栈深度）。
  - `LED_SetCurrent`：动态调节整屏亮度（改 `SEGEN3.SEGDRI<4:0>`，`0~30` = 0~30mA，`31` = 45mA）。
  - `LED_WriteRow`：写第 `row` 行（`0 ~ 9`）的 **9 位**像素亮灭数据（内部严格按手册顺序：先写 `LCDADD`，再写 `SEGEN3.LCDDATA8` 高位，最后写 `LCDDATA` 低 8 位）。
  - `LED_ReadRow`：回读指定行的 9 位显存（顺序：地址 → 读低 8 位 → 读高位 `LCDDATA8`）。
- **参数 `com_sel`**：`LED_COM_3` ~ `LED_COM_10`（实际使用了几根 LED 引脚就选几）。

---

## 13. RGB：单总线彩灯驱动

> 头文件：`inc/sc8f096_rgb.h` ｜ 源文件：`src/sc8f096_rgb.c`  
> **硬件约束**：发码引脚 `LED_DAT`（`RA5` 或 `RB2`，由 CONFIG `LED_DAT_PORT` 选定）须设为 **`TRIS=0` 输出**；**与 PD 模块共用 30 字节硬件缓存与 `0x19B`，严禁同时使用**。

---

### 13.1 `RGB_Init` 与 `RGB_DeInit`

```c
void RGB_Init(uint8_t timing_sel, uint8_t reset_sel);
void RGB_DeInit(void);
```

- **干什么用**：初始化硬件单总线归零码（WS2812/SK6812 等幻彩灯珠）发码器，硬件精准产生纳秒级 0/1 码与 RESET 码，不依赖 CPU 关中断软件死等发码；`DeInit` 关闭发码器。
- **参数选择**：

| 参数 | 可选宏 | 时序规格 |
|---|---|---|
| `timing_sel` | `RGB_TIMING_0`<br>`RGB_TIMING_1`<br>`RGB_TIMING_2`<br>`RGB_TIMING_3` | T0H=312.5ns, T0L=625ns ｜ T1H=625ns, T1L=312.5ns<br>T0H=250ns, T0L=1000ns ｜ T1H=875ns, T1L=375ns（**最接近 WS2812B 800kHz**）<br>T0H=312.5ns, T0L=875ns ｜ T1H=875ns, T1L=875ns<br>T0H=500ns, T0L=2000ns ｜ T1H=2000ns, T1L=500ns（400kHz 低速灯珠） |
| `reset_sel` | `RGB_RESET_100US`<br>`RGB_RESET_300US` | 帧尾 RESET 低电平 100µs<br>帧尾 RESET 低电平 300µs（**新款 WS2812B 推荐选 300µs**） |

- **底层寄存器展开**：
```c
PDEN    = 0;                                                  // 确保互斥的 PD 关闭
LEDCTR0 = 0x80U | (reset_sel & 0x08U) | (timing_sel & 0x06U); // LEDSW=1
LEDCTR1 = 0;
```

---

### 13.2 `RGB_SendUpTo10` 与 `RGB_SendStream`

```c
uint8_t RGB_SendUpTo10(const uint8_t *buf, uint8_t byte_cnt);
uint8_t RGB_SendStream(const uint8_t *buf, uint16_t total_bytes);
```

- **干什么用**：
  - `RGB_WAIT_TIMEOUT` 默认为 60000 次循环，可在编译参数中覆盖，范围 1～65535。每个等待点独立计数，单位不是微秒。
  - `RGB_SendUpTo10`：适合灯珠数 `<= 10` 颗（`byte_cnt <= 30`，每颗灯 3 字节 GRB）。把数据一次性填进 30 字节硬件 FIFO，置 `LEDSW_ST=1` 启动硬件自动发送并带超时（`RGB_WAIT_TIMEOUT`）等待完成，异常超时返回 `SC_TIMEOUT`。
  - `RGB_SendStream`：适合灯珠数 `> 10` 颗（任意颗数）。开启 `LEDSW_RT=1` 乒乓重发模式，利用硬件 `IF_15`（前 15 字节发完）和 `IF_30`（后 15 字节发完）交替续填半区，各等待点均带 `RGB_WAIT_TIMEOUT` 超时保护（超时自动复位 `LEDSW_ADR/RT/ST` 并返回 `SC_TIMEOUT`）。
- 两个发送函数均在非零长度配空缓冲时返回 `SC_PARAM_ERR`。长度为零时仍发出 30 个零字节。
- **底层寄存器展开（`RGB_SendUpTo10`）**：
```c
LEDCTR0 = s_rgb_cfg;      // LEDSW=1, LEDSW_RT=0
LEDCTR1 = 0x80U;          // LEDSW_ADR=1(允许写缓存), 地址=0
for (i = 0; i < 30; i++) {
    PDSDATA = (i < byte_cnt) ? buf[i] : 0U; // 0x19B 在 LEDSW_ADR=1 时写 RGB 缓存
    LEDCTR1++;
}
LEDSW_ADR = 0;
LEDSW_ST  = 1;            // 启动硬件发码 + 末尾自动发 RESET
while (LEDSW_ST) { CLRWDT(); }
```
- **示例**：
```c
const uint8_t led_grb[6] = { 0x00, 0xFF, 0x00,  0xFF, 0x00, 0x00 }; // 第1颗红, 第2颗绿
RGB_Init(RGB_TIMING_1, RGB_RESET_300US);
RGB_SendUpTo10(led_grb, 6U);
```

---

## 14. TOUCH：15 路电容触摸采集

> 头文件：`inc/sc8f096_touch.h` ｜ 源文件：`src/sc8f096_touch.c`  
> **硬件前提**：`RB6(CAP)` 必须外挂触摸参考电容；通道 `0~5` = `TK0~5(RB0~5)`，**通道 `6` 无效**，通道 `7~15` = `TK7(RB7), TK8~15(RA0~7)`。

---

### 14.1 `TK_Init` 与 `TK_DeInit`

```c
void TK_Init(uint8_t kvref, uint8_t kclk, uint8_t filt, uint8_t en_freq_hop, uint8_t ldo_sel);
void TK_DeInit(void);
```

- **干什么用**：配置电容触摸检测模块的比较电压、扫描时钟、数字滤波、抗干扰跳频和内部稳压 LDO，并打开总使能 `TKEN=1`；`DeInit` 关闭触摸模块省电。
- **参数选择**：

| 参数 | 可选宏 | 推荐选型 |
|---|---|---|
| `kvref` | `TK_VREF_0P5` / `0P6` / `0P7` | 触摸比较器阈值比例，常用 `TK_VREF_0P5` |
| `kclk` | `TK_CLK_DIV2` / `DIV4` / `DIV8` / `DIV16` | 触摸充放电时钟，手册推荐 `DIV4` 或 `DIV8` |
| `filt` | `TK_FILT_1` ~ `TK_FILT_8` | 硬件数字滤波拍数，常用 `TK_FILT_5` |
| `en_freq_hop` | `1U` / `0U` | `1`=开启跳频增强抗 EMC 干扰（推荐开） |
| `ldo_sel` | `TK_LDO_OFF_VDD` / `TK_LDO_2V0` / `TK_LDO_2V4` | 供电波动大时开内部 LDO（`TK_LDO_2V0` 或 `2V4`）稳定基准 |

---

### 14.2 `TK_ReadChannel`

```c
uint8_t TK_ReadChannel(uint8_t ch_0_to_15, uint16_t *out_val);
```

- **干什么用**：对单个触摸通道执行一次 16 位高精度 CDC 采集，得到原始计数值 `*out_val`（**无手触摸时数值大，手指按下电容增大 → 数值变小**；业务层把当前值与基准值做差即可判断是否按下）。
- **返回值**：`SC_OK`(0) 成功、`SC_PARAM_ERR`(4) 输出为空或通道无效（6 或 >15）、`SC_TIMEOUT`(2) 超时、`SC_ERR`(1) 计数器溢出(`KTOUT=1`)。
- **底层寄存器展开**：
```c
KEYCON0 = 0x02U;                              // KCAP=1(接通 RB6 外部电容), KEN=0
KEYCON1 = s_tk_con1_base | (ch_0_to_15 & 0x0FU);
KEYCON2 = s_tk_con2_cfg;
/* 9 个 NOP 等待模拟通道稳定 */
KEN = 1;                                      // 0->1 启动检测
while (!KDONE) { CLRWDT(); /* 带超时与喂狗等待完成 */ }
*out_val = ((uint16_t)KEYDATAH << 8) | KEYDATAL;
KEYCON0  = 0;                                 // 停止检测并复位结果寄存器
```

---

## 15. QC：快充 DP/DM 电压输出

> 头文件：`inc/sc8f096_qc.h` ｜ 源文件：`src/sc8f096_qc.c`  
> **固定引脚**：`DP = RC0`、`DM = RC1`。

---

### 15.1 `QC_SetDP` / `QC_SetDM` / `QC_SetQC2Voltage` / `QC_DeInit`

```c
void QC_SetDP(uint8_t volt_sel);
void QC_SetDM(uint8_t volt_sel);
void QC_SetQC2Voltage(uint8_t qc2_mode);
void QC_DeInit(void);
```

- **干什么用**：
  - `QC_SetDP` / `QC_SetDM`：独立控制 `RC0(DP)` 或 `RC1(DM)` 片内 LDO 输出 `0V`、`0.6V`、`3.3V` 或切回普通 IO（用于向 QC2.0/QC3.0 充电头发送握手电平或 200mV 步进脉冲）。
  - `QC_SetQC2Voltage`：一键输出标准 QC2.0 诱骗电压对应的 DP/DM 电平组合（需先按 BC1.2 协议保持 DP=0.6V 约 1.25s 后再切换）。
  - `QC_DeInit`：清零 `QCCON`，关闭双路 LDO 恢复 `RC0/RC1` 为普通 IO。
- **参数选择**：
  - `volt_sel`：`QC_VOLT_HIZ`(关 LDO) / `QC_VOLT_0V` / `QC_VOLT_0V6` / `QC_VOLT_3V3`。
  - `qc2_mode`：`QC2_MODE_5V`(0.6V/0V) / `QC2_MODE_9V`(3.3V/0.6V) / `QC2_MODE_12V`(0.6V/0.6V) / `QC2_MODE_20V`(3.3V/3.3V)。
- **底层寄存器展开（以 `QC_SetDP(QC_VOLT_3V3)` 为例）**：
```c
DPSEL = 1;    // 选 3.3V 档（0 为 0.6V 档）
DPDAT = 1;    // 1 输出所选电压（0 输出 0V）
DPEN  = 1;    // 使能 DP 内部 LDO，RC0 自动转为模拟输出态
```

---

## 16. PD：USB Type-C PD Sink 收发器

> 头文件：`inc/sc8f096_pd.h` ｜ 源文件：`src/sc8f096_pd.c`  
> **硬件约束**：固定使用 `CC0(RC2)`、`CC1(RC3)`；仅支持 **Sink（受电端）SOP 包**；使用前必须在 `inc/sc8f096_conf.h` 中设 **`SC_USE_PD 1` 且 `SC_USE_RGB 0`**。

---

### 16.1 `PD_CC_Config` / `PD_CC_GetCmpOut` / `PD_DetectAttach`

```c
void    PD_CC_Config(uint8_t cc_ch, uint8_t en_rd_5k1, uint8_t en_cmp, uint8_t en_hys, uint8_t vref_sel);
uint8_t PD_CC_GetCmpOut(uint8_t cc_ch);
uint8_t PD_DetectAttach(void);
```

- **干什么用**：
  - `PD_CC_Config`：单独配置 `CC0` 或 `CC1` 的 5.1kΩ 下拉电阻（`Rd`）与 CC 电压比较器阈值，用来识别充电头广播的供电能力（500mA / 1.5A / 3.0A）或拔出检测。
  - `PD_CC_GetCmpOut`：读取对应 CC 线电压是否高于比较器阈值（返回 `1` 或 `0`）。
  - `PD_DetectAttach`：一键做 **Type-C 正反插检测**——同时开启 CC0/CC1 的 5.1kΩ 下拉与 0.22V 比较器，返回实际接通的是 `PD_CC0`、`PD_CC1`，还是未插入 `PD_CC_NONE`。
- **参数 `vref_sel`**：`PD_CC_VREF_0V22`(接插检测) / `0V55` / `0V66`(1.5A Rp 门槛) / `1V23`(3.0A Rp 门槛)。

---

### 16.2 `PD_InitRx` 与 `PD_ReadRxPacket`

```c
void    PD_InitRx(uint8_t cc_ch, uint8_t en_rx_int);
uint8_t PD_ReadRxPacket(uint8_t *buf, uint8_t max_len, uint8_t *out_len);
```

- **干什么用**：
  - `PD_InitRx`：开启 PD 硬件接收器（自动 5b4b 解码、BMC 解码、CRC 校验），监听选定的 CC 线等待充电头发来 `Source_Capabilities`、`Accept`、`PS_RDY` 等 SOP 数据包。
  - `en_rx_int=0` 时由主循环轮询；选 `1` 时，随库 ISR 在 `PEIE && PDRIE && PDRIF` 时调用 `void PD_RxIRQHandler(void)`，先取完整包再通知应用。替换 ISR 时须保留这个入口。使用此接口时，由库清接收标志。主循环发现 GIE、PEIE 或 PDRIE 任一关闭时，会轮询待决的硬件包。
  - `PD_ReadRxPacket(buf, max_len, &len)` 是两种模式共用的主循环入口。内部保留一个最多 30 字节的完整包；第二包来得太快时保留旧包并报告丢包。

| 返回值 | 输出和后续处理 |
|---|---|
| `SC_OK` | 已复制完整包，`len` 是实际字节数；此包已消费。 |
| `SC_BUSY` | 暂无可交付的软件包；中断接收时硬件待决包可能还在等 ISR，`len=0`。 |
| `SC_BUFFER_SMALL` | `len` 是所需容量，目标缓冲区保持原值；包仍在，可用更大缓冲区重试。 |
| `SC_OVERFLOW` | 检测到丢包，`len=0`，本次 buf 内容不可用。若 A 已保存在软件槽、B 到达时槽仍满，先报告丢失 B；无更多丢包时下次读取返回较早的 A。若覆盖发生在硬件拷贝途中，则可能没有旧包可取。应用可据协议丢弃旧帧或重新同步。 |
| `SC_ERR` | CRC 错或硬件长度异常，丢弃该包，`len=0`。 |
| `SC_PARAM_ERR` | 缺少输出长度指针，或非零容量配空缓冲；不会消费包。 |

```c
uint8_t packet[30], len, rc;
PD_InitRx(PD_CC0, 1U);    // 已检测到有效 CC0，并配置好 CC 通路
SYS_EnableAllInt();
/* 主循环内 */
rc = PD_ReadRxPacket(packet, sizeof(packet), &len);
if (rc == SC_OK) { /* 解析 packet[0..len-1] */ }
```

---

### 16.3 `PD_SendPacket` 与 `PD_DeInit`

```c
uint8_t PD_SendPacket(uint8_t cc_ch, uint8_t ldo_1v1, const uint8_t *buf, uint8_t len_2_or_6);
void    PD_DeInit(void);
```

- **干什么用**：向充电头发送 **2 字节控制包**（如回复 `GoodCRC`）或 **6 字节数据包**（如 `Request` 申请 9V/12V/20V 档位）。硬件自动算 CRC、4b5b 编码、BMC 编码发出；**发完后函数自动切回接收模式（`PD_MODE=0`）**，以便接收对端应答。若硬件正在收包或有待取的接收标志，返回 `SC_BUSY`，主循环应先收包再重试。发送完成或超时均恢复原接收中断使能。若在检查空闲至切入发送的间隙出现接收完成标志，下一次读取以 `SC_OVERFLOW` 提示丢包。
- **参数选择**：
  - `cc_ch`：`PD_CC0` 或 `PD_CC1`（传入 `PD_DetectAttach()` 测出的有效线）。
  - `ldo_1v1`：推荐传 **`PD_TX_LDO_1V1`(1)**（标准 1.1V BMC 驱动电平）；`PD_TX_LDO_VDD`(0) 输出 VDD。
  - `len_2_or_6`：芯片硬件仅支持 **`2U`** 或 **`6U`**（传其他值返回 `SC_PARAM_ERR`）。
- **底层寄存器展开**：
```c
/* 通过参数检查与接收忙检查后，PDRIE 已暂时关闭。 */
PDCON0 = 0x84U | (ldo_1v1 ? 0x40U : 0U) | ((cc_ch == PD_CC1) ? 0x08U : 0U);
LEDSW_ADR = 0;
PDCON1 = 0x40U | ((len_2_or_6 == 6U) ? 0x20U : 0U);
for (i = 0; i < len_2_or_6; i++) {
    PDADD = (i << 5) | (PDADD & 0x1FU);
    PDSDATA = buf[i];
}
PDSEN = 0;
PDSIF = 0;
SEND_ST = 1;
/* 等待硬件结束，循环内喂狗；超时则清 SEND_ST。 */
PDSIF = 0;
if (PDRIF) { s_rx_lost = 1U; PDRIF = 0; }
PD_MODE = 0;  // 恢复接收后，对端应答可产生新的 PDRIF
if (rx_ie) { PDRIE = 1; }
```
