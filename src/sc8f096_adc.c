/******************************************************************************
 * @file    sc8f096_adc.c
 * @brief   SC8F096 12 位 ADC 驱动实现
 * @note    1. 已内联参考源切换逻辑，节省 1 级硬件堆栈（适配 8 级堆栈限制）。
 *          2. 首次开启或超时重启 ADON 自动补足 >=20us 稳定延时。
 *          3. 每次转换结束按 clk_div 自动补足 >=2 TAD 间隔，满足手册连续采样要求。
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_ADC
#include "../inc/sc8f096_adc.h"

/* 初始化 ADC（启用或更换 LDO 档位等待 120us，首次开启 ADON 等待 >20us） */
void ADC_Init(uint8_t clk_div, uint8_t vref_sel)
{
    uint8_t old_ref;
    old_ref = (uint8_t)(ADCON1 & 0x07U);
    vref_sel &= 0x07U;
    ADCON1 = vref_sel; /* ADFM=0，左对齐 */
    if ((vref_sel & 0x04U) && old_ref != vref_sel) { SC_DELAY_US(120); }
    ADCON0 = (uint8_t)((clk_div & 0xC0U) | 0x01U); /* ADON = 1 */
    SC_DELAY_US(30);
}

/* 关闭 ADC 以降低功耗 */
void ADC_DeInit(void)
{
    ADCON0 = 0;
    ADCON1 = 0;
}

/* 单次 12 位 ADC 采样（左对齐，返回 SC_OK 或 SC_TIMEOUT） */
uint8_t ADC_ReadRaw12(uint8_t ch, uint8_t clk_div, uint8_t vref_sel, uint16_t *out_val)
{
    uint8_t timeout;
    uint8_t ch_lo;
    uint8_t was_on;
    uint8_t old_ref;

    if (!out_val) { return SC_PARAM_ERR; }
    /* 1. 内联切换参考源（减少 1 级硬件堆栈占用） */
    old_ref = (uint8_t)(ADCON1 & 0x07U);
    vref_sel &= 0x07U;
    ADCON1 = vref_sel; /* ADFM=0，左对齐 */
    if ((vref_sel & 0x04U) && old_ref != vref_sel) { SC_DELAY_US(120); }
    if (ch & 0x10U) { CHS4 = 1; }
    else            { CHS4 = 0; }
    ch_lo = (uint8_t)(ch & 0x0FU);

    /* 2. 不能在同一指令同时置 ADON 和 GODONE；若此前 ADON=0 需补足 >20us 稳定延时 */
    was_on = ADON;
    ADCON0 = (uint8_t)((clk_div & 0xC0U) | (ch_lo << 2) | 0x01U);
    if (!was_on)
    {
        SC_DELAY_US(25);
    }
    else
    {
        NOP();
        NOP();
        NOP();
        NOP();
        SC_DELAY_US(2);
    }

    /* 3. 启动转换并带超时等待 */
    GODONE  = 1;
    timeout = 250U;
    while (GODONE)
    {
        SC_DELAY_US(2);
        if (--timeout == 0U)
        {
            ADCON0 = 0;
            ADCON1 = 0;
            SC_DELAY_US(100);
            return SC_TIMEOUT;
        }
    }

    *out_val = (uint16_t)(((uint16_t)ADRESH << 4) | (uint16_t)(ADRESL >> 4));

    /* 4. 手册要求：GODONE 归零后至少等待 2 TAD 再启动下一次转换 */
    if (clk_div == ADC_CLK_DIV128)      { SC_DELAY_US(16); }
    else if (clk_div == ADC_CLK_DIV64)  { SC_DELAY_US(8);  }
    else if (clk_div == ADC_CLK_DIV32)  { SC_DELAY_US(4);  }
    else                                { SC_DELAY_US(2);  }

    return SC_OK;
}

/* 连续采样 10 次，去掉 1 个最大值与 1 个最小值，取中间 8 次平均 */
uint8_t ADC_ReadAvg12(uint8_t ch, uint8_t clk_div, uint8_t vref_sel, uint16_t *out_val)
{
    uint8_t  i;
    uint16_t cur;
    uint16_t vmax;
    uint16_t vmin;
    uint32_t sum;
    uint8_t  ret;

    if (!out_val) { return SC_PARAM_ERR; }
    sum  = 0UL;
    vmax = 0U;
    vmin = 0xFFFFU;

    for (i = 0U; i < 10U; i++)
    {
        ret = ADC_ReadRaw12(ch, clk_div, vref_sel, &cur);
        if (ret != SC_OK)
        {
            return ret;
        }
        if (cur > vmax) { vmax = cur; }
        if (cur < vmin) { vmin = cur; }
        sum += cur;
    }

    sum -= vmax;
    sum -= vmin;
    *out_val = (uint16_t)(sum >> 3);
    return SC_OK;
}

/* 利用内部 1.2V 基准电压反算当前芯片 VDD 电压（单位：mV）
 * 公式：VDD(mV) = 4096 * 1200 / AD_BG */
uint8_t ADC_MeasureVddMv(uint8_t clk_div, uint16_t *out_mv)
{
    uint16_t bg_ad;
    uint8_t  ret;

    if (!out_mv) { return SC_PARAM_ERR; }
    ret = ADC_ReadAvg12(ADC_CH_BG_1V2, clk_div, ADC_VREF_VDD, &bg_ad);
    if ((ret != SC_OK) || (bg_ad == 0U))
    {
        return SC_ERR;
    }

    *out_mv = (uint16_t)(4915200UL / (uint32_t)bg_ad);
    return SC_OK;
}

#endif /* SC_USE_ADC */
