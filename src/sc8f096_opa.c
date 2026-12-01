/******************************************************************************
 * @file    sc8f096_opa.c
 * @brief   SC8F096 运放 OPA 驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_OPA
#include "../inc/sc8f096_opa.h"

/* 初始化运放为正常工作模式（自动配置 RA4/RA5 及 RA3 为模拟输入态） */
void OPA_Init(uint8_t out_to_pin, uint8_t out_to_adc30, uint8_t enable_filter)
{
    uint8_t cfg;

    /* OPA_P(RA4) 与 OPA_S(RA5) 必须设为模拟输入 */
    TRISA  |= 0x30U;
    ANSEL0 |= 0x30U;
    if (out_to_pin)
    {
        /* 手册明确要求：OPA_O(RA3) 接外部输出时也必须设为输入态 */
        TRISA  |= 0x08U;
        ANSEL0 |= 0x08U;
    }

    OPACOFM = 0; /* 正常模式，保持出厂默认调零位 */

    cfg = 0x80U; /* OPA_EN = 1 */
    if (out_to_pin)    { cfg |= 0x40U; } /* OPA_OEN */
    if (out_to_adc30)  { cfg |= 0x10U; } /* OPA_ADC -> ADCH30 */
    if (enable_filter) { cfg |= 0x01U; } /* OPA_FT  */
    OPACON = cfg;
}

void OPA_DeInit(void)
{
    OPACON  = 0;
    OPACOFM = 0;
}

/* 软件失调电压调零（按手册 19.1.3 流程：短接输入端并扫频查找翻转点）
 * use_pos_input: 1 = 调零参考接正端 OPA_P(不可悬空)，0 = 接负端 OPA_S(不可悬空)
 * 返回：找到的最佳 OPAADJ<4:0> 调零值 */
uint8_t OPA_CalibrateOffset(uint8_t use_pos_input)
{
    uint8_t adj;
    uint8_t init_out;
    uint8_t base_bits;

    OPA_EN    = 1;
    base_bits = (uint8_t)(0x40U | (use_pos_input ? 0x20U : 0x00U)); /* OPACOFM=1 */

    OPAADJ = base_bits; /* 从 0x00 开始 */
    SC_DELAY_US(200);
    init_out = OPADOUT;

    for (adj = 1U; adj < 32U; adj++)
    {
        OPAADJ = (uint8_t)(base_bits | adj);
        SC_DELAY_US(200);
        if (OPADOUT != init_out)
        {
            break;
        }
    }

    if (adj >= 32U) { adj = 16U; }
    OPAADJ = adj; /* OPACOFM=0 回到正常模式并保留调零值 */
    return adj;
}

#endif /* SC_USE_OPA */
