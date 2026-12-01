/******************************************************************************
 * @file    sc8f096_pwm.c
 * @brief   SC8F096 10 位 PWM 驱动实现（严格遵循先高 2 位后低 8 位锁存顺序）
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_PWM
#include "../inc/sc8f096_pwm.h"

void PWM_InitBase(uint8_t group, uint8_t clk_div, uint16_t period_0_to_3, uint16_t period_4)
{
    uint8_t th;
    PWMCON0 = (uint8_t)(clk_div & 0xE0U); /* 先关闭各通道并设定分频 */
    PWMCON1 = (uint8_t)((PWMCON1 & 0x3FU) | (group & 0xC0U));
    PWMCON2 = 0;

    th = (uint8_t)(PWMTH & 0x30U); /* 保留 PWM4 占空比高 2 位 */
    th |= (uint8_t)((period_0_to_3 >> 8) & 0x03U);
    th |= (uint8_t)(((period_4 >> 8) & 0x03U) << 2);
    PWMTH  = th;
    PWMTL  = (uint8_t)(period_0_to_3 & 0xFFU);
    PWMT4L = (uint8_t)(period_4 & 0xFFU);
    PWMIF  = 0;
}

void PWM_SetPeriod03(uint16_t period_10bit)
{
    PWMTH = (uint8_t)((PWMTH & 0xFCU) | ((period_10bit >> 8) & 0x03U));
    PWMTL = (uint8_t)(period_10bit & 0xFFU);
}

void PWM_SetPeriod4(uint16_t period_10bit)
{
    PWMTH  = (uint8_t)((PWMTH & 0xF3U) | (((period_10bit >> 8) & 0x03U) << 2));
    PWMT4L = (uint8_t)(period_10bit & 0xFFU);
}

/* 设置 10 位占空比（严格先写高 2 位缓存，再写低 8 位触发完整 10 位锁存） */
void PWM_SetDuty(uint8_t ch, uint16_t duty_10bit)
{
    uint8_t hi;
    uint8_t lo;
    hi = (uint8_t)((duty_10bit >> 8) & 0x03U);
    lo = (uint8_t)(duty_10bit & 0xFFU);

    switch (ch)
    {
        case PWM_CH0:
            PWMDH  = (uint8_t)((PWMDH & 0xFCU) | hi);
            PWMD0L = lo;
            break;
        case PWM_CH1:
            PWMDH  = (uint8_t)((PWMDH & 0xF3U) | (hi << 2));
            PWMD1L = lo;
            break;
        case PWM_CH2:
            PWMDH  = (uint8_t)((PWMDH & 0xCFU) | (hi << 4));
            PWMD2L = lo;
            break;
        case PWM_CH3:
            PWMDH  = (uint8_t)((PWMDH & 0x3FU) | (hi << 6));
            PWMD3L = lo;
            break;
        case PWM_CH4:
            PWMTH  = (uint8_t)((PWMTH & 0xCFU) | (hi << 4));
            PWMD4L = lo;
            break;
        default:
            break;
    }
}

/* 设置各通道极性（对应位为 1 表示反相输出） */
void PWM_SetPolarity(uint8_t invert_mask)
{
    PWMCON2 = (uint8_t)(invert_mask & 0x1FU);
}

/* 配置死区互补模式（死区时间 td = (dt + 1) * THSI * DT_DIV） */
void PWM_ConfigDeadTime(uint8_t dt_div, uint8_t en_01, uint8_t dt01_6bit, uint8_t en_23, uint8_t dt23_6bit)
{
    uint8_t c1;
    c1 = (uint8_t)(PWMCON1 & 0xC0U); /* 保留 PWMIO_SEL */
    c1 |= (uint8_t)(dt_div & 0x03U);
    if (en_01) { c1 |= 0x10U; }
    if (en_23) { c1 |= 0x20U; }
    PWM01DT = (uint8_t)(dt01_6bit & 0x3FU);
    PWM23DT = (uint8_t)(dt23_6bit & 0x3FU);
    PWMCON1 = c1;
}

/* 使能指定 PWM 通道（调用前需确保对应引脚 TRIS=0 输出） */
void PWM_Start(uint8_t ch_mask)
{
    PWMCON0 |= (uint8_t)(ch_mask & 0x1FU);
}

/* 关闭指定 PWM 通道（关闭后引脚恢复普通 IO 输出状态） */
void PWM_Stop(uint8_t ch_mask)
{
    PWMCON0 &= (uint8_t)(~(ch_mask & 0x1FU));
}

/* 使能/禁止 PWM0~3 周期匹配中断（PWM4 无中断） */
void PWM_EnableInt(uint8_t enable)
{
    if (enable)
    {
        PWMIF = 0;
        PEIE  = 1;
        PWMIE = 1;
    }
    else
    {
        PWMIE = 0;
    }
}

#endif /* SC_USE_PWM */
