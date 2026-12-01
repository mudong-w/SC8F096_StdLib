/******************************************************************************
 * @file    sc8f096_tim.c
 * @brief   SC8F096 TIMER0 / TIMER1 / TIMER2 驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_TIM
#include "../inc/sc8f096_tim.h"

/*======================== TIMER0 ========================*/
#if SC_USE_SYS
extern uint8_t sc_wdt_uses_prescaler;
uint8_t sc_tim0_uses_prescaler;
#endif
uint8_t TIM0_Init(uint8_t clk_src, uint8_t div_sel, uint8_t init_val, uint8_t enable_int)
{
    uint8_t opt;
    if (div_sel != TIM0_DIV_1 && div_sel > TIM0_DIV_256) { return SC_PARAM_ERR; }
#if SC_USE_SYS
    if (div_sel != TIM0_DIV_1 && sc_wdt_uses_prescaler) { return SC_BUSY; }
#endif
    T0IE = 0;
    CLRWDT();

    opt = (uint8_t)(OPTION_REG & 0x40U); /* 保留 INTEDG 边沿配置 */

    if (clk_src == TIM0_CLK_LSE)
    {
        opt |= 0x80U; /* T0LSE_EN = 1 */
    }
    else if (clk_src == TIM0_CLK_T0CKI_RISE)
    {
        opt |= 0x20U; /* T0CS = 1, T0SE = 0 */
    }
    else if (clk_src == TIM0_CLK_T0CKI_FALL)
    {
        opt |= 0x30U; /* T0CS = 1, T0SE = 1 */
    }

    if (div_sel == TIM0_DIV_1)
    {
        if (PSA)
        {
            opt |= (uint8_t)(OPTION_REG & 0x0FU); /* 保留当前 WDT 周期 */
        }
        else
        {
            /* 手册 8.2.4：从 Timer0 转给 WDT，先用最大分频过渡。 */
            TMR0 = 0;
            CLRWDT();
            OPTION_REG = (uint8_t)(opt | 0x0FU);
            opt |= 0x08U; /* WDT 基础周期 */
        }
    }
    else
    {
        opt |= (uint8_t)(div_sel & 0x07U); /* PSA = 0 */
    }

    OPTION_REG = opt;
#if SC_USE_SYS
    sc_tim0_uses_prescaler = (div_sel != TIM0_DIV_1);
#endif
    TMR0 = init_val;
    T0IF = 0;
    if (enable_int)
    {
        T0IE = 1;
    }
    return SC_OK;
}

/* 结束库对 Timer0 的使用。硬件计数器没有独立的停止位。 */
void TIM0_DeInit(void)
{
    T0IE = 0;
    T0IF = 0;
#if SC_USE_SYS
    sc_tim0_uses_prescaler = 0U;
#endif
}

/* 中断中补偿重载 TMR0（叠加当前已计数值，修正中断响应延迟） */
void TIM0_Reload(uint8_t init_val)
{
    TMR0 += init_val;
}

/*======================== TIMER1 ========================*/
void TIM1_Init(uint8_t clk_src, uint8_t div_sel, uint16_t init_val, uint8_t enable_int)
{
    uint8_t cfg;
    uint16_t settle_ms;
    TMR1IE = 0;
    T1CON  = 0;

    cfg = (uint8_t)(div_sel & 0x30U);
    if (clk_src == TIM1_CLK_T1CKI_SYNC)
    {
        cfg |= 0x02U; /* TMR1CS=1, T1SYNC=0 */
    }
    else if (clk_src == TIM1_CLK_T1CKI_ASYNC)
    {
        cfg |= 0x06U; /* TMR1CS=1, T1SYNC=1 */
    }
    else if (clk_src == TIM1_CLK_LSE_ASYNC)
    {
        cfg |= 0x0EU; /* 先开 LP 振荡器，计数器保持停止 */
        T1CON = cfg;
        for (settle_ms = 0U; settle_ms < TIM1_LSE_STARTUP_MS; settle_ms++)
        {
            CLRWDT();
            SC_DELAY_MS(1);
        }
    }

    TMR1H  = (uint8_t)(init_val >> 8);
    TMR1L  = (uint8_t)(init_val & 0xFFU);
    TMR1IF = 0;
    T1CON  = (uint8_t)(cfg | 0x01U); /* TMR1ON = 1 */

    if (enable_int)
    {
        PEIE   = 1;
        TMR1IE = 1;
    }
}

/* 配置 TIMER1 T1G(RB7) 门控功能 */
void TIM1_ConfigGate(uint8_t gate_en, uint8_t active_high)
{
    T1GINV = active_high ? 1 : 0;
    TMR1GE = gate_en ? 1 : 0;
}

/* 停表安全写入 16 位计数值（避免异步写争用） */
void TIM1_SetCount(uint16_t val)
{
    uint8_t was_on;
    was_on = TMR1ON;
    TMR1ON = 0;
    TMR1H  = (uint8_t)(val >> 8);
    TMR1L  = (uint8_t)(val & 0xFFU);
    TMR1ON = was_on;
}

/* 中断中安全叠加重载 TMR1（短停计时 + 软件 16 位算进位，彻底消除读-改-写进位竞态） */
void TIM1_ReloadAdd(uint16_t init_val)
{
    uint8_t  was_on;
    uint16_t sum_lo;
    uint8_t  high_add;

    was_on   = TMR1ON;
    TMR1ON   = 0;
    sum_lo   = (uint16_t)TMR1L + (uint16_t)(init_val & 0xFFU);
    high_add = (uint8_t)(init_val >> 8);
    if (sum_lo > 0xFFU)
    {
        high_add++;
    }
    TMR1L  = (uint8_t)(sum_lo & 0xFFU);
    TMR1H  = (uint8_t)(TMR1H + high_add);
    TMR1ON = was_on;
}

/* 防翻转读取 16 位计数值 */
uint16_t TIM1_GetCount(void)
{
    uint8_t h1, l, h2;
    do
    {
        h1 = TMR1H;
        l  = TMR1L;
        h2 = TMR1H;
    } while (h1 != h2);
    return (uint16_t)(((uint16_t)h1 << 8) | l);
}

/*======================== TIMER2 ========================*/
void TIM2_Init(uint8_t clk_src, uint8_t pre_div, uint8_t post_div_1_to_16, uint8_t pr2_val, uint8_t enable_int)
{
    uint8_t post;
    TMR2IE = 0;
    T2CON  = 0;

    if (post_div_1_to_16 < 1U)  { post_div_1_to_16 = 1U; }
    if (post_div_1_to_16 > 16U) { post_div_1_to_16 = 16U; }
    post = (uint8_t)((post_div_1_to_16 - 1U) << 3);

    PR2    = pr2_val;
    T2CON  = (uint8_t)((clk_src & 0x80U) | post | 0x04U | (pre_div & 0x03U));
    TMR2 = 0; /* 芯片只有在 TMR2ON=1 时允许写计数器 */
    TMR2IF = 0;

    if (enable_int)
    {
        PEIE   = 1;
        TMR2IE = 1;
    }
}

#endif /* SC_USE_TIM */
