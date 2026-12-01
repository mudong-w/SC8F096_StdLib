/******************************************************************************
 * @file    sc8f096_sys.c
 * @brief   SC8F096 系统时钟、看门狗、复位源与休眠驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_SYS
#include "../inc/sc8f096_sys.h"

#if SC_USE_TIM
/* 库显式申请的 WDT 分频，供 TIM0_Init 在修改共享 OPTION_REG 前检查。 */
uint8_t sc_wdt_uses_prescaler;
extern uint8_t sc_tim0_uses_prescaler;
#endif
static uint8_t s_wake_reason = 0xFFU;

/* 设置系统主频（保留当前 SWDTEN 状态） */
void SYS_SetClock(uint8_t clk_sel)
{
    uint8_t swdt;
    swdt = (uint8_t)(OSCCON & 0x02U);
    OSCCON = (uint8_t)((clk_sel & 0x70U) | swdt);
}

/* 配置 WDT 软件开关与分频比（安全切换预分频器给 WDT）
 * 注：仅当 CONFIG.WDT = DISABLE 时，sw_enable=0 才能关闭 WDT */
uint8_t SYS_WDT_Config(uint8_t sw_enable, uint8_t div_sel)
{
    uint8_t opt;
    if (sw_enable && div_sel > WDT_DIV_128) { return SC_PARAM_ERR; }
#if SC_USE_TIM
    if (sw_enable && div_sel != WDT_DIV_1 && sc_tim0_uses_prescaler)
    {
        return SC_BUSY;
    }
#endif

    CLRWDT();
    /* PSA=0 且 WDT 只要基础周期时，可以维持 Timer0 的当前分配。 */
    if (sw_enable && (PSA || div_sel != WDT_DIV_1))
    {
        opt = (uint8_t)(OPTION_REG & 0xF0U);
        if (!PSA)
        {
            TMR0 = 0;
            CLRWDT();
            OPTION_REG = (uint8_t)(opt | 0x0FU); /* 手册 8.2.4 过渡分频 */
        }
        OPTION_REG = (uint8_t)(opt | 0x08U | div_sel);
    }
    SWDTEN = sw_enable ? 1 : 0;
#if SC_USE_TIM
    sc_wdt_uses_prescaler = (sw_enable && div_sel != WDT_DIV_1) ? 1U : 0U;
#endif
    CLRWDT();
    return SC_OK;
}

/* 软件关闭 WDT（前提：CONFIG.WDT 必须配置为 DISABLE） */
void SYS_WDT_Disable(void)
{
    (void)SYS_WDT_Config(0U, WDT_DIV_1);
}

/* 读取芯片复位/唤醒原因（建议在 main 入口执行 CLRWDT 前调用） */
uint8_t SYS_GetResetReason(void)
{
    if (s_wake_reason != 0xFFU) { return s_wake_reason; }
    if (TO)
    {
        return PD ? SYS_RST_POR : SYS_RST_WAKE_INT;
    }
    else
    {
        return PD ? SYS_RST_WDT_RUN : SYS_RST_WDT_SLEEP;
    }
}

/* 关闭所有模拟与数字外设模块并清除全部外设中断使能/标志（进入深度休眠前调用） */
void SYS_DisableAllPeripherals(void)
{
    INTCON   = 0;
#if SC_USE_TIM
    sc_tim0_uses_prescaler = 0U; /* 全局停用时释放 Timer0 的库内申请 */
#endif
    PIE1     = 0;
    PIR1     = 0;
    PIE2     = 0;
    PIR2     = 0;

    ADCON0   = 0;
    ADCON1   = 0;
    CMP1CON0 = 0;
    CMP2CON0 = 0;
    PWMCON0  = 0;
    KEYCON0  = 0;
    KEYCON2  = 0;
    QCCON    = 0;
    CC0CON   = 0;
    CC1CON   = 0;
    PDCON0   = 0;
    OPACON   = 0;
    LEDCTR0  = 0;
    LCDCON0  = 0;
    LCDCON1  = 0;
    COMEN    = 0;
    SEGEN0   = 0;
    SEGEN1   = 0;
    SEGEN2   = 0;
    IICEN    = 0;
    TXSTA0   = 0;
    RCSTA0   = 0;
    TXSTA1   = 0;
    RCSTA1   = 0;
    TMR1ON   = 0;
    TMR2ON   = 0;
}

/* 进入休眠模式（调用前请自行配置好唤醒源及未用 IO 输出固定电平）
 * disable_wdt: 1 = 休眠前软件关 WDT（需 CONFIG.WDT=DISABLE），0 = 保持 WDT */
void SYS_EnterSleep(uint8_t disable_wdt)
{
    uint8_t gie_bak = GIE;
    while (GIE) { GIE = 0; }
    if (disable_wdt)
    {
        SWDTEN = 0;
#if SC_USE_TIM
        sc_wdt_uses_prescaler = 0U;
#endif
    }
    CLRWDT();
    SLEEP();
    NOP();
    NOP();
    /* 保留唤醒时的 TO/PD，再喂狗、恢复中断并处理待决事件。 */
    if (TO) { s_wake_reason = PD ? SYS_SLEEP_SKIPPED : SYS_RST_WAKE_INT; }
    else    { s_wake_reason = PD ? SYS_RST_WDT_RUN : SYS_RST_WDT_SLEEP; }
    CLRWDT();
    if (gie_bak) { GIE = 1; }
}

/* 毫秒级阻塞延时（期间自动喂狗，基于内置 SC_DELAY_MS(1)；按 SC_FCPU_DIV 标定） */
void SYS_DelayMs(uint16_t ms)
{
    while (ms--)
    {
        CLRWDT();
        SC_DELAY_MS(1);
    }
}

#endif /* SC_USE_SYS */
