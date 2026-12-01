/******************************************************************************
 * @file    main.c
 * @brief   SC8F096 标准库综合示例工程（适配 QFN32 最小系统板）
 * @note    板载资源对应关系（见最小系统原理图 V10）：
 *            - RD6 : 指示灯 D1（高电平点亮）
 *            - RB2 : 按键 S1（低电平有效，需开内部上拉 WPUB2）
 *            - RC4/RC5 : ICSPCLK / ICSPDAT
 *          示例功能：
 *            1. 系统主频 16MHz，关闭 RC2/RC3 默认下拉，未用 IO 输出低防悬空；
 *            2. TIMER2 产生 1ms 系统节拍，每 500ms 翻转 RD6 LED；
 *            3. 按下 RB2 按键时：读取当前 VDD 电压(mV)，开机计数在启动时写入 EEPROM；
 *            4. UART0 (9600bps) 收到字节后原样回发（回环测试）；
 *            5. PWM0 (A 组 RA0) 输出 16kHz、50% 占空比方波（可按需屏蔽）。
 ******************************************************************************/
#include "inc/sc8f096_lib.h"

static volatile uint16_t s_vdd_mv   = 0U;
static volatile uint16_t s_boot_cnt = 0U;

void main(void)
{
    uint16_t last_led_tick;
    uint16_t now_tick;
    uint16_t key_since;
    uint8_t  key_state; /* 0=松开，1=按下消抖，2=已处理 */
    uint8_t  rx_byte;

    /* 1. 系统时钟与基础 I/O 初始化 */
    SYS_FeedWDT();
    SYS_SetClock(SYS_CLK_16M);      /* 内部 HSI 16MHz (OSCCON=0x70 区间) */
    SYS_WDT_Config(1U, WDT_DIV_16); /* WDT 周期约 256ms */
    GPIO_InitAllDefault();          /* 全 IO 数字输出低 + 关闭 RC2/RC3 5.1K 下拉 */

    /* 2. 配置板载资源：RD6 推挽输出(LED D1)，RB2 上拉输入(按键 S1) */
    GPIO_SetMode(GPIO_PORTD, GPIO_PIN_6, GPIO_DIR_OUT, GPIO_PULL_NONE, GPIO_MODE_DIGITAL);
    GPIO_SetMode(GPIO_PORTB, GPIO_PIN_2, GPIO_DIR_IN,  GPIO_PULL_UP,   GPIO_MODE_DIGITAL);

    /* 3. 初始化 TIMER2 为 1ms 周期中断
     *    FSYS=16MHz -> FSYS/4=4MHz，预分频 1:16 -> 250kHz，PR2=249 -> 250 计数 = 1ms */
    TIM2_Init(TIM2_CLK_FSYS_DIV4, TIM2_PRE_16, 1U, 249U, 1U);

    /* 4. 初始化 ADC（3.3V 系统下用 FHSI/32 = 500kHz）并测一次当前 VDD */
    ADC_Init(ADC_CLK_DIV32, ADC_VREF_VDD);
    ADC_MeasureVddMv(ADC_CLK_DIV32, (uint16_t *)&s_vdd_mv);

    /* 5. 初始化 UART0：16MHz 下 9600bps (SPBRG0 = 103) + 接收中断 */
    UART0_InitAsync(UART_BRG_9600, (SC_UART0_RX_QUEUE_SIZE != 0U));

    /* 6. 初始化 PWM0 (A 组 RA0)：FHSI/4=4MHz，周期 249 -> 16kHz，50% 占空比 */
    GPIO_SetMode(GPIO_PORTA, GPIO_PIN_0, GPIO_DIR_IN, GPIO_PULL_NONE, GPIO_MODE_DIGITAL);
    PWM_InitBase(PWM_GROUP_A, PWM_CLK_DIV4, 249U, 249U);
    PWM_SetDuty(PWM_CH0, 124U);
    PWM_Start(PWM_MASK_CH0);
    GPIO_SetMode(GPIO_PORTA, GPIO_PIN_0, GPIO_DIR_OUT, GPIO_PULL_NONE, GPIO_MODE_DIGITAL);

    /* 7. 读取 EEPROM 地址 0x00 的开机计数并加 1 存回 */
    s_boot_cnt = EE_ReadWord(0x00U);
    if (s_boot_cnt == 0xFFFFU) { s_boot_cnt = 0U; }
    s_boot_cnt++;
    EE_WriteWordVerify(0x00U, s_boot_cnt);

    /* 8. 开启全局中断 */
    SYS_EnableAllInt();
    UART0_SendString("SC8F096 StdLib Ready\r\n");

    last_led_tick = TIM2_GetTick();
    key_since = last_led_tick;
    key_state = 0U;

    while (1)
    {
        SYS_FeedWDT();

        /* 500ms 翻转板载 RD6 LED */
        now_tick = TIM2_GetTick();
        if ((uint16_t)(now_tick - last_led_tick) >= 500U)
        {
            last_led_tick = now_tick;
            GPIO_ToggleD(GPIO_PIN_6);
        }

        /* UART0 接收回环演示 */
#if SC_UART0_RX_QUEUE_SIZE
        if (UART0_ReadBuffered(&rx_byte) == SC_OK)
#else
        if (UART0_ReadByte(&rx_byte) == SC_OK)
#endif
        {
            UART0_SendByte(rx_byte);
        }

        /* 检测板载 RB2 按键 S1（低电平按下） */
        if (GPIO_ReadPin(GPIO_PORTB, GPIO_PIN_2))
        {
            key_state = 0U;
        }
        else if (key_state == 0U)
        {
            key_since = now_tick;
            key_state = 1U;
        }
        else if (key_state == 1U && (uint16_t)(now_tick - key_since) >= 20U)
        {
            key_state = 2U;
            ADC_MeasureVddMv(ADC_CLK_DIV32, (uint16_t *)&s_vdd_mv);
            UART0_SendString("Key S1 Pressed\r\n");
        }
    }
}
