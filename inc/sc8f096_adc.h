/******************************************************************************
 * @file    sc8f096_adc.h
 * @brief   SC8F096 12 位 ADC 驱动（支持 30 通道 + OPA + 1.2V 基准反算 VDD）
 * @note    1. ADFM=0 左对齐为 12 位结果；ADFM=1 右对齐仅保留高 10 位结果。
 *          2. 进入 LDO 或更换内部 LDO 档位时等待 120us，同档连续读取无需重复等待。
 *          3. 内部 LDO 参考下最大有效精度约 8 位，建议按手册降速 ADCS。
 ******************************************************************************/
#ifndef __SC8F096_ADC_H__
#define __SC8F096_ADC_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* ADC 转换时钟分频（ADCON0.ADCS<1:0>，基于 16MHz FHSI） */
#define ADC_CLK_DIV16       0x00U   /* 1MHz   (VDD 4.0~5.5V, VREF=VDD) */
#define ADC_CLK_DIV32       0x40U   /* 500kHz (VDD 2.7~4.0V, VREF=VDD) */
#define ADC_CLK_DIV64       0x80U   /* 250kHz (LDO 3.0V/2.4V @ 3.3V)   */
#define ADC_CLK_DIV128      0xC0U   /* 125kHz (LDO 2.0V @ 3.3V)        */

/* ADC 参考电压配置（写入 ADCON1 低 3 位：LDO_EN + LDO_SEL<1:0>） */
#define ADC_VREF_VDD        0x00U   /* VDD 作为参考电压 */
#define ADC_VREF_LDO_2V0    0x04U   /* 内部 LDO 2.0V (LDO_EN=1, SEL=00) */
#define ADC_VREF_LDO_2V4    0x06U   /* 内部 LDO 2.4V (LDO_EN=1, SEL=10) */
#define ADC_VREF_LDO_3V0    0x07U   /* 内部 LDO 3.0V (LDO_EN=1, SEL=11) */

/* 特殊内部通道编号（0~29 对应 AN0~AN29） */
#define ADC_CH_OPA          30U     /* 内部运放 OPA 输出 */
#define ADC_CH_BG_1V2       31U     /* 内部 1.2V 基准电压 */

/* API 函数声明 */
void    ADC_Init(uint8_t clk_div, uint8_t vref_sel);
void    ADC_DeInit(void);
/* 三个测量接口均要求有效输出指针。空指针返回 SC_PARAM_ERR，保持 ADC 配置。 */
uint8_t ADC_ReadRaw12(uint8_t ch, uint8_t clk_div, uint8_t vref_sel, uint16_t *out_val);
uint8_t ADC_ReadAvg12(uint8_t ch, uint8_t clk_div, uint8_t vref_sel, uint16_t *out_val);
uint8_t ADC_MeasureVddMv(uint8_t clk_div, uint16_t *out_mv);

#endif /* __SC8F096_ADC_H__ */
