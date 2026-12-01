# SC8F096 标准外设驱动库（SC8F096_StdLib）

面向中微半导体 **SC8F096 系列**（8K×16-bit ROM、336B RAM、8 级硬件堆栈）设计的轻量级扁平 C 标准外设库，依据《SC8F096 用户手册 V1.0.3》、《SC8F096ADXX 注意事项 V1.0》及官方 `SC8F096.h` 完整封装。

## 第一次使用

1. 在仓库主页选择 **Code → Download ZIP** 并完整解压，或执行下面的命令克隆仓库。保留工程文件与 `inc/`、`src/` 的相对位置。

   ```sh
   git clone https://github.com/mudong-w/SC8F096_StdLib.git
   ```

2. 在 Windows 安装 **SCMCU IDE V2.00.17**，用它打开根目录的 [SC8F096_StdLib.scw](SC8F096_StdLib.scw)。工程目标为 `SC8F096`，依赖的 `sc.h` 和器件头文件由厂商工具链提供。[中微官方下载页](https://www.mcu.com.cn/Products/369/pids/1.html)
3. 首次编译保留随库配置。示例主频为 16 MHz、指令分频为 4T。在工程 CONFIG 中核对 `FCPU_DIV` 和板上串口、PWM 的引脚映射。改成 2T 时，在 [配置头文件](inc/sc8f096_conf.h) 同步设置 `SC_FCPU_DIV=2`。执行编译并检查链接结果。
4. 使用配套烧录工具将 IDE 生成的 `.SCX` 写入与示例接线一致的 QFN32 板。示例将未用 GPIO 初始化为低电平输出，并在每次启动时更新 EEPROM 地址 `0x00` 的计数。使用自制板时，先核对引脚连接和 EEPROM 地址用途。[示例源码](main.c)

| 上板后怎样检查 | 示例的预期表现 |
|---|---|
| 观察 RD6 指示灯 | 每 500 ms 翻转一次，完整亮灭周期约 1 秒。 |
| 按 CONFIG 所选引脚连接 USART0，终端设为 9600、8N1 | 复位后显示 `SC8F096 StdLib Ready`。发送一个字节，板子回显同一字节。 |
| 按下 RB2（低电平有效） | 串口输出 `Key S1 Pressed`，并更新示例中的 VDD 测量值。 |

### 集成到自己的工程

1. 保留 `inc/` 和 `src/` 目录，把 `inc` 加入头文件搜索路径。在业务代码中写 `#include "sc8f096_lib.h"`。
2. 在 `inc/sc8f096_conf.h` 打开需要的 `SC_USE_xxx`，把对应的 `src/sc8f096_*.c` 加入工程。例如仅使用 GPIO 和系统延时时，保留 SYS、GPIO 两个模块，加入 `sc8f096_sys.c` 和 `sc8f096_gpio.c`。RGB 与 PD 共用硬件缓存，二者择一启用。
3. 使用中断时，加入模板或将所需分支合并到已有 ISR。芯片共用一个中断向量。使用库的 `TIM2_GetTick()` 时同时保留模板中的节拍变量、读取函数和 Timer2 中断分支。[统一中断模板](sc8f096_it.c)
4. 按外设查初始化顺序、参数和返回值。下面是只启用 SYS 和 GPIO 的最小入口，用于检查与示例相同的 RD6 高电平点亮指示灯。[完整 API 指南](API_Guide.md)

```c
#include "sc8f096_lib.h"

void main(void)
{
    SYS_SetClock(SYS_CLK_16M);
    GPIO_SetMode(GPIO_PORTD, GPIO_PIN_6, GPIO_DIR_OUT, GPIO_PULL_NONE, GPIO_MODE_DIGITAL);
    while (1)
    {
        GPIO_ToggleD(GPIO_PIN_6);
        SYS_DelayMs(500U);
    }
}
```

## 实现与兼容性

- **编码**：全部 `.c` / `.h` / `.scw` 源码均为 **GBK + CRLF**，在 SCMCU IDE 原生编辑器中打开中文注释无乱码。
- **架构风格**：轻量级扁平函数 + 零开销宏，支持在 `inc/sc8f096_conf.h` 中按模块宏开关（`SC_USE_xxx`）自由裁剪，未启用的模块不占 ROM/RAM。
- **已规避官方 Demo 中的已知问题**：
  1. 修正 UART0/1 波特率表：16MHz `FHSI` 下 9600bps 为 `SPBRG = 103`（官方 Demo 误写为 51 即 19200bps）。
  2. 修正 Timer1 中断叠加重载低字节进位丢失问题（`TIM1_ReloadAdd`）。
  3. 修正 LED 正反推驱动引脚方向未全设输入态的问题，以及 9-bit 显存先写 `LCDDATA8` 再写 `LCDDATA` 的顺序。
  4. 修正 `RC2/RC3` 复位默认开启 5.1kΩ 下拉（`CC0_RD/CC1_RD = 1`）导致的普通 IO / LCD 电平异常。
  5. 修正 ADC 切换内部 LDO 参考源的 `>=100us` 稳定延时，及 CMP 使能后的 `>=10us` 稳定延时。
  6. 修正触摸 `KEYCON2.TKLDO_SEL` 实际为 Bit1（`0x02`）而非官方注释的 `0x04`。
  7. 编译期强制检测 `SC_USE_RGB` 与 `SC_USE_PD` 互斥（两者共用 30 字节硬件缓存与 `0x19B`）。
  8. **底层加固（V1.1）**：
     - **8 级硬件堆栈扁平化**：内联 `ADC_ReadRaw12` 参考源切换、内联 `I2C` 标志等待并扁平化 `I2C_MasterReadReg`（从 4 级栈压至 2 级）、扁平化 `GPIO_ReadPin` / `LED_Init` / `LED_ClearAll`，并新增零栈深宏 `GPIO_ReadA/B/C/D(mask)`；
     - **硬件时序与竞态加固**：`ADC_ReadRaw12` 重启 `ADON` 补足 `>=25us` 且转换后按 `clk_div` 补足 `>=2 TAD`；`TIM1_ReloadAdd` 短停 `TMR1ON` 并改用软件 16 位算进位，消除硬件自增进位竞态；
     - **防喂狗死锁与长等待喂狗**：`UART0/1_SendByte` 增加 `SPEN/TXEN` 检查与 `UART_TX_TIMEOUT`、`RGB_SendUpTo10/SendStream` 增加 `RGB_WAIT_TIMEOUT`；`I2C` 等待宏与 `TK_ReadChannel` 超时循环补全 `CLRWDT()` 防短周期 WDT 误复位；
     - **深度休眠、防闪屏与可重入提醒**：`SYS_DisableAllPeripherals` 同步清零 `INTCON/PIE1/PIR1/PIE2/PIR2`、`TXSTA/RCSTA`、`LCD/SEG`；`LED_Init` 先清 10 行显存再开 `LEDEN=1`；明确 EEPROM/ROM 读写禁止在中断内调用。

---

## 目录结构

```text
SC8F096_StdLib/
├── SC8F096_StdLib.scw      # SCMCU IDE 工程文件（可直接打开编译）
├── main.c                  # QFN32 最小系统板综合演示程序
├── sc8f096_it.c            # 统一中断入口模板（0x0004）
├── README.md               # 本文档
├── API_Guide.md            # 16 个模块的函数、参数、返回值和示例
├── inc/
│   ├── sc8f096_conf.h      # 主频与 16 个外设模块裁剪开关
│   ├── sc8f096_lib.h       # 总头文件（业务代码只需包含这一个）
│   ├── sc8f096_sys.h       # 系统时钟 / WDT / 复位源 / 低功耗休眠 / 延时
│   ├── sc8f096_gpio.h      # GPIO 方向 / 电平 / 上下拉 / 模拟 / 大电流
│   ├── sc8f096_exti.h      # INT 外部中断 & PA/PB 电平变化中断
│   ├── sc8f096_tim.h       # TIMER0 / TIMER1 / TIMER2（含 32.768kHz LSE）
│   ├── sc8f096_pwm.h       # 5 路 10 位 PWM（含死区互补与极性）
│   ├── sc8f096_adc.h       # 12 位 ADC（30 通道 + OPA + 1.2V 反算 VDD）
│   ├── sc8f096_eeprom.h    # 256 字程序 EEPROM 读写 & 8K ROM 只读
│   ├── sc8f096_uart.h      # USART0 & USART1 异步通信
│   ├── sc8f096_i2c.h       # 硬件 I2C 主机（带超时）& 从机
│   ├── sc8f096_cmp.h       # 比较器 CMP1 & CMP2（含 VDD 电压监测）
│   ├── sc8f096_opa.h       # 运算放大器 OPA（含软件失调调零）
│   ├── sc8f096_lcd_led.h   # 硬件 LCD(6x24) & LED(10x9 正反推)
│   ├── sc8f096_rgb.h       # RGB 单总线彩灯（单次 10 灯 / 乒乓流式多灯）
│   ├── sc8f096_touch.h     # 15 路电容触摸原始 CDC 采集
│   ├── sc8f096_qc.h        # QC 快充 DP/DM 电压档位控制
│   └── sc8f096_pd.h        # USB Type-C PD Sink 物理层收发
└── src/
    └── sc8f096_*.c         # 各模块实现文件（均受 SC_USE_xxx 开关控制）
```

---

## 已有工程升级

| 使用场景 | 调用约定 |
|---|---|
| Timer0 和 WDT 同时运行 | `TIM0_Init`、`SYS_WDT_Config` 现在返回状态；两者同时申请多倍分频时返回 `SC_BUSY`。停止使用 Timer0 时调用 `TIM0_DeInit()` 释放申请。全局停用外设也会释放 Timer0 的申请。检查配置返回值后再依赖 WDT 或定时周期。 |
| Timer1 / Timer2 | LSE 启动先等待 `TIM1_LSE_STARTUP_MS`（默认 1000 ms，按板校准）。`TIM2_POST(16)` 可直接传给 `TIM2_Init`；业务读节拍用 `TIM2_GetTick()`。 |
| 异步串口 | 常量用 `UART_CALC_BRG`，动态值用 `UART_TryCalcBRG`。`SC_UART0_RX_QUEUE_SIZE` 默认 16（可存 15 字节），上限 64。设为 0 可完全裁剪软件队列。此时示例选轮询；主动传 `en_rx_int=1` 仍会开启接收中断，默认 ISR 会读走字节，需保留数据时在该分支保存。 |
| I²C 从机 | 随库 ISR 处理地址、数据及 SCL 释放。默认回送最后写入的一个字节；应用可替换读写行为。 |
| PD 接收 | 轮询和中断共用 `PD_ReadRxPacket`，ISR 调用 `PD_RxIRQHandler`。`SC_BUFFER_SMALL` 可按返回长度重试，`SC_OVERFLOW` 提示丢包。任一接收中断开关关闭时可轮询。发送碰到待取包或正在收包会返回 `SC_BUSY`，先收包再重试。 |
| 低功耗 | `SYS_EnterSleep` 返回后用 `SYS_GetResetReason` 读取唤醒快照；参数为 1 时，唤醒后按需重新开启软件 WDT；睡眠指令被待决中断跳过时返回 `SYS_SLEEP_SKIPPED`。 |

## 各模块核心 API 速查

| 模块               | 头文件                 | 常用 API                                                                                                                                                 |
| ---------------- | ------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **系统/WDT/休眠**    | `sc8f096_sys.h`     | `SYS_SetClock(SYS_CLK_16M)`、`SYS_WDT_Config(1, WDT_DIV_16)`、`SYS_GetResetReason()`、`SYS_DisableAllPeripherals()`、`SYS_EnterSleep(1)`、`SYS_DelayMs(ms)` |
| **GPIO**         | `sc8f096_gpio.h`    | `GPIO_InitAllDefault()`、`GPIO_SetMode(port, pin, dir, pull, analog)`、`GPIO_Write()`、`GPIO_Toggle()`、`GPIO_ReadPin()`、`GPIO_ConfigLedPinHighCurrent()`  |
| **外部/IOC 中断**    | `sc8f096_exti.h`    | `EXTI_INT_Init(edge, en)`、`EXTI_PA_Init(mask, en)`、`EXTI_PB_Init(mask, en)`、`EXTI_ClearPAFlag()`、`EXTI_ClearPBFlag()`                                  |
| **定时器**          | `sc8f096_tim.h`     | `TIM0_Init()`、`TIM0_Reload()`、`TIM1_Init()`、`TIM1_ReloadAdd()`、`TIM1_GetCount()`、`TIM2_Init()`                                                         |
| **10 位 PWM**     | `sc8f096_pwm.h`     | `PWM_InitBase(group, div, pr03, pr4)`、`PWM_SetDuty(ch, duty10)`、`PWM_ConfigDeadTime()`、`PWM_SetPolarity()`、`PWM_Start()`、`PWM_Stop()`                  |
| **12 位 ADC**     | `sc8f096_adc.h`     | `ADC_Init(div, vref)`、`ADC_ReadRaw12()`、`ADC_ReadAvg12()`、`ADC_MeasureVddMv(div, &mv)`                                                                 |
| **EEPROM / ROM** | `sc8f096_eeprom.h`  | `EE_ReadWord(addr)`、`EE_WriteWord(addr, val)`、`EE_WriteWordVerify()`、`ROM_ReadWord(addr)`、`ROM_ReadLowByte(addr)`                                      |
| **USART0 / 1**   | `sc8f096_uart.h`    | `UART0_InitAsync(UART_BRG_9600, en_rx)`、`UART0_SendByte()`、`UART0_SendString()`、`UART0_ReadByte()`（UART1 同名接口）                                         |
| **硬件 I2C**       | `sc8f096_i2c.h`     | `I2C_MasterInit(36)`、`I2C_MasterWriteReg()`、`I2C_MasterReadReg()`、`I2C_MasterReadMulti()`、`I2C_SlaveInit()`、`I2C_SlaveSetMask()`                       |
| **比较器 CMP1/2**   | `sc8f096_cmp.h`     | `CMP1_Init(...)`、`CMP1_InitVddMonitor(CMP_VDD_3V00, CMP_INT_FALLING, 1)`、`CMP1_GetOutput()`（CMP2 同名接口）                                                 |
| **运放 OPA**       | `sc8f096_opa.h`     | `OPA_Init(out_pin, out_adc30, filter)`、`OPA_CalibrateOffset(use_pos)`、`OPA_DeInit()`                                                                   |
| **LCD / LED**    | `sc8f096_lcd_led.h` | `LCD_Init(...)`、`LCD_WriteSeg()`、`LED_Init(...)`、`LED_WriteRow(row, data9)`、`LED_ReadRow()`                                                            |
| **RGB 彩灯**       | `sc8f096_rgb.h`     | `RGB_Init(RGB_TIMING_0, RGB_RESET_300US)`、`RGB_SendUpTo10()`、`RGB_SendStream()`                                                                        |
| **触摸按键**         | `sc8f096_touch.h`   | `TK_Init(TK_VREF_0P5, TK_CLK_DIV4, TK_FILT_5, 1, TK_LDO_2V0)`、`TK_ReadChannel(ch, &val)`                                                               |
| **QC 快充**        | `sc8f096_qc.h`      | `QC_SetDP(volt)`、`QC_SetDM(volt)`、`QC_SetQC2Voltage(QC2_MODE_9V)`                                                                                      |
| **USB PD Sink**  | `sc8f096_pd.h`      | `PD_DetectAttach()`、`PD_InitRx(cc, en_int)`、`PD_ReadRxPacket()`、`PD_SendPacket(cc, PD_TX_LDO_1V1, buf, len)`                                           |

---

## 硬件注意与移植提示

- **堆栈深度**：SC8F096 仅有 **8 级硬件堆栈**（主循环与中断共用），请勿在中断中深层嵌套调用库函数或使用 32 位乘除/取模运算；中断内读写 IO 优先使用 `GPIO_SetHighX / SetLowX / ToggleX / ReadX` 零栈深宏。
- **PORT 读-改-写（RMW）**：SC8F096 无独立输出锁存器 `LATx`，若同一端口同时存在主循环输出脚与中断翻转输出脚，操作 `PORTx` 时建议短时关中断保护或使用软件影子变量。
- **RGB 与 PD 互斥**：使用 PD 时，需在 `inc/sc8f096_conf.h` 中将 `SC_USE_RGB` 设为 `0`、`SC_USE_PD` 设为 `1`。
- **低功耗休眠**：进入 `SYS_EnterSleep()` 前务必先调用 `SYS_DisableAllPeripherals()`（已内置清空所有外设及中断标志），再配置唤醒源并将所有未用悬空脚设为输出低电平。
- **延时基准**：库驱动统一使用 `SC_DELAY_US/MS`。16 MHz 下，2T 的同一段延时需要 4T 的两倍指令周期。运行中改变系统频率后，固定周期延时会随之变化。

## 验证范围

使用 SCMCU IDE V2.00.17 附带的 XC8 V1.45，以 SC8F096 为目标进行命令行编译和链接。下表是随库 `main.c` 的占用；不同业务调用会改变链接结果。

| 配置 | 程序字 | 数据 RAM |
|---|---:|---:|
| RGB 开、PD 关，4T（随库默认） | 1791 | 87 B |
| RGB 关、PD 开，4T | 1858 | 119 B |
| RGB 开、PD 关，2T 延时配置 | 1805 | 87 B |
| RGB 开、PD 关，4T，UART0 队列裁剪为 0（示例轮询） | 1732 | 64 B |

XC8 汇编清单确认，队列为 0 时接收数组、读写索引和溢出标志均无 RAM 分配。PD 收发同时由主循环和中断参与的验证工程中，只生成一个 `PD_RxIRQHandler`，USART1 默认中断先读一次 `RCREG1`，再按需内联复位 `CREN1` 以清除溢出。

另以独立入口实际引用了 RGB 单次/流式发送及 PD 收发接口，均能链接。PC 寄存器模型覆盖了分频器冲突、计数回绕、唤醒快照、串口队列溢出、I²C 从机读写、PD 整包及缓冲区不足重试。尚未进行板级测试，晶振起振时间、实际 2T/4T 延时、I²C 时钟延长和 PD 连续收包时序需用实板确认。


### 本轮底层回归

| 检查 | 方法与结果 |
|---|---|
| UART0 队列边界 | 原版 64 字节可链接，128、256 字节均报 XC8 1250，找不到连续空间放置 `s_rx_queue`。修复后 0、2、16、64 均完成目标链接，3、128、256 均在配置头报错。N=0 的目标清单无队列和索引符号。 |
| PD 接收与中断 | 模型遍历 GIE、PEIE、PDRIE 的 8 种组合，另测 CRC 错、长度超过 30、缓冲不足后重读、邮箱已满、复制中又收到包，以及 PEIE 屏蔽期间由 Timer0 进入统一中断。目标汇编中先关闭 PDRIE，再读取和清除丢包标志，最后按进入时的值恢复 PDRIE。 |
| PD 收发交接 | 模型验证待取包和接收中的忙返回、交接残留标志报告丢包、超时停止发送、恢复 RX 后能读取下一包，覆盖接收中断原先开和关两种情况。用户手册 22.3～22.5 指定 PDCNT 为只读，收发地址分别占用 PDADD 的低五位和高三位。 |
| ADC、WDT 与无效指针 | 两个 ADC 入口均测试了 VDD、2.0 V、2.4 V、3.0 V 共 16 种有向切换，验证 120 µs 延时请求。Timer0 分频申请在单独关中断时保留，全局停用外设后可交给 WDT。检查必填指针为空时返回值与寄存器快照，同时验证 RGB 的零长度填零行为。 |
| 配置覆盖 | 9 组有效配置完成目标编译和链接，包括独立调用 PD、RGB 接口及关闭 TIM 的工程。4 个主机模型构建共执行 254 次断言（含各构建重复的公共测试）。目标编译保留 1090 未使用变量告警。 |

厂商《SC8F096ADXX 注意事项》明确要求从 VDD 切到 LDO 等待至少 100 µs。不同 LDO 档位之间沿用库的 120 µs 等待值，实际首样精度与 PD 收发切换时序尚待实板测量。

## 许可证

本仓库的驱动、示例和文档采用 MIT 许可证。使用或分发时，请保留版权声明和许可文本。[LICENSE](LICENSE)
