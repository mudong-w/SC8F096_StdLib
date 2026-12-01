/******************************************************************************
 * @file    sc8f096_cmp.c
 * @brief   SC8F096 比较器 CMP1 & CMP2 驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_CMP
#include "../inc/sc8f096_cmp.h"

void CMP1_Init(uint8_t pos_sel, uint8_t neg_sel, uint8_t out_en, uint8_t out_inv,
               uint8_t an_en, uint8_t rbias_lvds, uint8_t int_edge, uint8_t enable_int)
{
    uint8_t c0;
    uint8_t c1;

    CMP1IE   = 0;
    CMP1CON0 = 0;

    c0 = (uint8_t)((pos_sel & 0x40U) | (neg_sel & 0x38U));
    if (out_inv) { c0 |= 0x04U; }
    if (out_en)  { c0 |= 0x01U; }

    c1 = (uint8_t)((int_edge & 0x80U) | (rbias_lvds & 0x3FU));
    if (an_en) { c1 |= 0x40U; }

    CMP1CON1 = c1;
    CMP1CON0 = (uint8_t)(c0 | 0x80U); /* CMP1EN = 1 */
    SC_DELAY_US(15);                   /* 手册要求使能后延时 >=10us 待输出稳定 */
    CMP1IF = 0;

    if (enable_int)
    {
        PEIE   = 1;
        CMP1IE = 1;
    }
}

/* 快捷配置 CMP1 监测 VDD 电压（当 VDD 低于阈值时输出变 0，常用下降沿中断） */
void CMP1_InitVddMonitor(uint8_t vdd_threshold, uint8_t int_edge, uint8_t enable_int)
{
    CMP1_Init(CMP_POS_VR, CMP_NEG_BG_1V2, 0U, 0U, 0U, vdd_threshold, int_edge, enable_int);
}

void CMP1_DeInit(void)
{
    CMP1IE   = 0;
    CMP1CON0 = 0;
    CMP1CON1 = 0;
    CMP1IF   = 0;
}

void CMP2_Init(uint8_t pos_sel, uint8_t neg_sel, uint8_t out_en, uint8_t out_inv,
               uint8_t an_en, uint8_t rbias_lvds, uint8_t int_edge, uint8_t enable_int)
{
    uint8_t c0;
    uint8_t c1;

    CMP2IE   = 0;
    CMP2CON0 = 0;

    c0 = (uint8_t)((pos_sel & 0x40U) | (neg_sel & 0x38U));
    if (out_inv) { c0 |= 0x04U; }
    if (out_en)  { c0 |= 0x01U; }

    c1 = (uint8_t)((int_edge & 0x80U) | (rbias_lvds & 0x3FU));
    if (an_en) { c1 |= 0x40U; }

    CMP2CON1 = c1;
    CMP2CON0 = (uint8_t)(c0 | 0x80U); /* CMP2EN = 1 */
    SC_DELAY_US(15);
    CMP2IF = 0;

    if (enable_int)
    {
        PEIE   = 1;
        CMP2IE = 1;
    }
}

void CMP2_InitVddMonitor(uint8_t vdd_threshold, uint8_t int_edge, uint8_t enable_int)
{
    CMP2_Init(CMP_POS_VR, CMP_NEG_BG_1V2, 0U, 0U, 0U, vdd_threshold, int_edge, enable_int);
}

void CMP2_DeInit(void)
{
    CMP2IE   = 0;
    CMP2CON0 = 0;
    CMP2CON1 = 0;
    CMP2IF   = 0;
}

#endif /* SC_USE_CMP */
