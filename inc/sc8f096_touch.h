/******************************************************************************
 * @file    sc8f096_touch.h
 * @brief   SC8F096 15 路电容触摸按键原始 CDC 数据采集驱动
 * @note    1. 通道 0~5 对应 TK0~TK5，通道 7~15 对应 TK7~TK15（通道 6 无效，RB6 为 CAP）。
 *          2. 手指按下时电容变大 -> 采集到的 16 位计数值变小。
 *          3. 已修正官方 CheckTouchKey.h 中 TKLDO_SEL 注释误写为 0x04 的问题（实为 Bit1=0x02）。
 ******************************************************************************/
#ifndef __SC8F096_TOUCH_H__
#define __SC8F096_TOUCH_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 比较器参考电压比例 (KEYCON1.KVREF<1:0>) */
#define TK_VREF_0P5         0x00U   /* 0.5 * TKVREF */
#define TK_VREF_0P6         0x80U   /* 0.6 * TKVREF */
#define TK_VREF_0P7         0xC0U   /* 0.7 * TKVREF */

/* 触摸检测时钟分频 (KEYCON1.KCLK<1:0>，基于 16MHz FHSI) */
#define TK_CLK_DIV2         0x00U
#define TK_CLK_DIV4         0x10U
#define TK_CLK_DIV8         0x20U
#define TK_CLK_DIV16        0x30U

/* 数字滤波次数 (KEYCON2.CAP_LVBO<2:0>) */
#define TK_FILT_1           0x00U
#define TK_FILT_2           0x20U
#define TK_FILT_3           0x40U
#define TK_FILT_4           0x60U
#define TK_FILT_5           0x80U
#define TK_FILT_6           0xA0U
#define TK_FILT_7           0xC0U
#define TK_FILT_8           0xE0U

/* 触摸 LDO 配置 (KEYCON2.TKLDOEN & TKLDO_SEL) */
#define TK_LDO_OFF_VDD      0x00U   /* 不开 LDO，用 VDD 作参考 */
#define TK_LDO_2V0          0x08U   /* 开启触摸 LDO = 2.0V (Bit3=1, Bit1=0) */
#define TK_LDO_2V4          0x0AU   /* 开启触摸 LDO = 2.4V (Bit3=1, Bit1=1) */

void    TK_Init(uint8_t kvref, uint8_t kclk, uint8_t filt, uint8_t en_freq_hop, uint8_t ldo_sel);
void    TK_DeInit(void);
/* out_val 必填，空指针返回 SC_PARAM_ERR，不启动采样。 */
uint8_t TK_ReadChannel(uint8_t ch_0_to_15, uint16_t *out_val);

#endif /* __SC8F096_TOUCH_H__ */
