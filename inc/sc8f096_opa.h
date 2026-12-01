/******************************************************************************
 * @file    sc8f096_opa.h
 * @brief   SC8F096 运算放大器 OPA 驱动（含正常模式与软件失调调零）
 * @note    1. 引脚固定：OPA_P=RA4、OPA_S=RA5、OPA_O=RA3。
 *          2. 手册 19.1.2 要求：用到的 OPA 引脚（含输出脚 OPA_O）均须设为输入态。
 ******************************************************************************/
#ifndef __SC8F096_OPA_H__
#define __SC8F096_OPA_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

void    OPA_Init(uint8_t out_to_pin, uint8_t out_to_adc30, uint8_t enable_filter);
void    OPA_DeInit(void);
uint8_t OPA_CalibrateOffset(uint8_t use_pos_input);

#endif /* __SC8F096_OPA_H__ */
