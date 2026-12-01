/******************************************************************************
 * @file    sc8f096_exti.c
 * @brief   SC8F096 外部中断与端口电平变化中断驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_EXTI
#include "../inc/sc8f096_exti.h"

/* 初始化 INT 外部中断（调用前请确保对应 RA0 或 RB0 已配置为数字输入） */
void EXTI_INT_Init(uint8_t edge, uint8_t enable_int)
{
    INTE   = 0;
    INTEDG = (edge == EXTI_EDGE_RISING) ? 1 : 0;
    INTF   = 0;
    if (enable_int)
    {
        INTE = 1;
    }
}

void EXTI_INT_Enable(uint8_t enable)
{
    if (enable)
    {
        INTF = 0;
        INTE = 1;
    }
    else
    {
        INTE = 0;
    }
}

/* 初始化 PORTA 电平变化中断（自动锁存初值并开启 PEIE） */
void EXTI_PA_Init(uint8_t pin_mask, uint8_t enable_int)
{
    volatile uint8_t dummy;
    RAIE   = 0;
    ANSEL0 &= (uint8_t)(~pin_mask);
    TRISA  |= pin_mask;
    IOCA   = pin_mask;
    dummy  = PORTA;
    (void)dummy;
    RAIF   = 0;
    if (enable_int)
    {
        PEIE = 1;
        RAIE = 1;
    }
}

void EXTI_PA_Disable(void)
{
    RAIE = 0;
    IOCA = 0;
    RAIF = 0;
}

/* 初始化 PORTB 电平变化中断（自动锁存初值） */
void EXTI_PB_Init(uint8_t pin_mask, uint8_t enable_int)
{
    volatile uint8_t dummy;
    RBIE   = 0;
    ANSEL1 &= (uint8_t)(~pin_mask);
    TRISB  |= pin_mask;
    IOCB   = pin_mask;
    dummy  = PORTB;
    (void)dummy;
    RBIF   = 0;
    if (enable_int)
    {
        RBIE = 1;
    }
}

void EXTI_PB_Disable(void)
{
    RBIE = 0;
    IOCB = 0;
    RBIF = 0;
}

#endif /* SC_USE_EXTI */
