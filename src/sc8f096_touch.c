/******************************************************************************
 * @file    sc8f096_touch.c
 * @brief   SC8F096 电容触摸按键驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_TOUCH
#include "../inc/sc8f096_touch.h"

static uint8_t s_tk_con1_base = 0x10U;
static uint8_t s_tk_con2_cfg  = 0x99U;

/* 初始化触摸模块参数（调用前请按硬件设计将触摸脚与 RB6/CAP 清 0 预放电） */
void TK_Init(uint8_t kvref, uint8_t kclk, uint8_t filt, uint8_t en_freq_hop, uint8_t ldo_sel)
{
    s_tk_con1_base = (uint8_t)((kvref & 0xC0U) | (kclk & 0x30U));
    s_tk_con2_cfg  = (uint8_t)((filt & 0xE0U) | (en_freq_hop ? 0x10U : 0x00U) | (ldo_sel & 0x0AU) | 0x01U);
    KEYCON0 = 0;
    KEYCON2 = s_tk_con2_cfg; /* TKEN = 1 */
}

void TK_DeInit(void)
{
    KEYCON0 = 0;
    KEYCON2 = 0;
}

/* 采集单个触摸通道的 16 位原始计数值（通道 6 无效自动返回 SC_PARAM_ERR） */
uint8_t TK_ReadChannel(uint8_t ch_0_to_15, uint16_t *out_val)
{
    uint16_t timeout;
    uint8_t  overflow;

    if (!out_val || (ch_0_to_15 == 6U) || (ch_0_to_15 > 15U))
    {
        return SC_PARAM_ERR;
    }

    KEYCON0 = 0x02U; /* KCAP=1(使能 RB6 外部电容口), KEN=0 */
    KEYCON1 = (uint8_t)(s_tk_con1_base | (ch_0_to_15 & 0x0FU));
    KEYCON2 = s_tk_con2_cfg;

    NOP(); NOP(); NOP(); NOP(); NOP();
    NOP(); NOP(); NOP(); NOP();

    KEN = 1; /* 0->1 启动单次检测 */
    timeout = 60000U;
    while (!KDONE)
    {
        CLRWDT();
        if (--timeout == 0U)
        {
            KEYCON0 = 0;
            return SC_TIMEOUT;
        }
    }

    overflow = KTOUT;
    *out_val = (uint16_t)(((uint16_t)KEYDATAH << 8) | KEYDATAL);
    KEYCON0  = 0; /* 停止检测并复位结果寄存器 */

    return overflow ? SC_ERR : SC_OK;
}

#endif /* SC_USE_TOUCH */
