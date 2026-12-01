/******************************************************************************
 * @file    sc8f096_it.c
 * @brief   SC8F096 统一中断服务函数模板（单中断向量 0x0004）
 * @note    1. SC8F096 所有中断共用唯一入口 void interrupt ISR(void)，无硬件嵌套。
 *          2. 按需在对应 if 分支中编写业务逻辑，未用到的中断模块可保持注释。
 *          3. 切勿在中断服务函数中清 WDT，也不要做长耗时阻塞操作。
 ******************************************************************************/
#include "inc/sc8f096_lib.h"

#if SC_USE_TIM
volatile uint16_t g_sys_tick_1ms; /* 兼容旧符号，业务读取用 TIM2_GetTick */

uint16_t TIM2_GetTick(void)
{
    uint16_t value;
    uint8_t gie_bak = GIE;
    while (GIE) { GIE = 0; }
    value = g_sys_tick_1ms;
    if (gie_bak) { GIE = 1; }
    return value;
}
#endif

#if SC_USE_I2C
/* 默认从机演示：主机可读回最后写入的数据字节。 */
static uint8_t s_slave_reply = 0xFFU;
#endif

void interrupt SC8F096_ISR(void)
{
#if SC_USE_TIM
    /* TIMER0 溢出中断 */
    if (T0IE && T0IF)
    {
        TIM0_ClearFlag();
        /* 示例：TIM0_Reload(6U); */
    }
#endif
#if SC_USE_EXTI
    /* INT 外部引脚中断 */
    if (INTE && INTF)
    {
        EXTI_ClearIntFlag();
    }
    /* PORTB 电平变化中断（先读 PORTB 锁存再清 RBIF） */
    if (RBIE && RBIF)
    {
        EXTI_ClearPBFlag();
    }
#endif

    /* 内核中断也会进入本向量；屏蔽外设时保留其待决标志。 */
    if (!PEIE) { return; }

#if SC_USE_TIM
    /* TIMER2 周期匹配中断（示例配置为 1ms 节拍） */
    if (TMR2IE && TMR2IF)
    {
        TIM2_ClearFlag();
        g_sys_tick_1ms++;
    }
    /* TIMER1 溢出中断 */
    if (TMR1IE && TMR1IF)
    {
        TIM1_ClearFlag();
        /* 示例：TIM1_ReloadAdd(63536U); */
    }
#endif
#if SC_USE_EXTI
    /* PORTA 电平变化中断（先读 PORTA 锁存再清 RAIF） */
    if (RAIE && RAIF)
    {
        EXTI_ClearPAFlag();
    }
#endif

#if SC_USE_UART
    /* USART0 接收中断（读 RCREG0 自动清 RC0IF） */
    if (RC0IE && RC0IF)
    {
#if SC_UART0_RX_QUEUE_SIZE
        UART0_RxIRQHandler();
#else
        (void)RCREG0; /* 无队列时在此取走字节；自定义接收可在此保存 */
        if (OERR0)
        {
            CREN0 = 0;
            NOP();
            CREN0 = 1;
        }
#endif
    }

    /* USART1 接收中断 */
    if (RC1IE && RC1IF)
    {
        (void)RCREG1; /* 读 volatile 寄存器取走字节，业务处理可放在这里 */
        if (OERR1)
        {
            CREN1 = 0;
            NOP();
            CREN1 = 1;
        }
    }
#endif

#if SC_USE_CMP
    /* 比较器 1 中断 */
    if (CMP1IE && CMP1IF)
    {
        CMP1_ClearFlag();
    }

    /* 比较器 2 中断 */
    if (CMP2IE && CMP2IF)
    {
        CMP2_ClearFlag();
    }
#endif

#if SC_USE_PWM
    /* PWM0~3 周期匹配中断（注意 PWM4 无中断） */
    if (PWMIE && PWMIF)
    {
        PWM_ClearFlag();
    }
#endif

#if SC_USE_I2C
    /* I2C 从机/主机中断 */
    if (IICIE && IICIF)
    {
        uint8_t status = IICSTAT;
        uint8_t dat;
        I2C_ClearFlag();
        if (IICOV || IICWCOL)
        {
            if (status & 0x01U) { dat = IICBUF; }
            IICOV = 0;
            IICWCOL = 0;
        }
        else if (status & 0x04U) /* R/W=1：主机读 */
        {
            if (!(status & 0x20U) && (status & 0x01U)) { dat = IICBUF; }
            /* 地址或后续 ACK 使硬件拉低 SCL；NACK/STOP 后无需再填发送数据。 */
            if (!IICCKP && !(status & 0x10U)) { IICBUF = s_slave_reply; }
        }
        else if (status & 0x01U) /* 主机写：读取地址或数据，清除 BF */
        {
            dat = IICBUF;
            if (status & 0x20U) { s_slave_reply = dat; }
        }
        I2C_SlaveReleaseClk();
    }
#endif

#if SC_USE_PD
    /* PD 接收完成中断 */
    if (PDRIE && PDRIF)
    {
        PD_RxIRQHandler();
    }
#endif
}
