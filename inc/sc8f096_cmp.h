/******************************************************************************
 * @file    sc8f096_cmp.h
 * @brief   SC8F096 比较器 CMP1 & CMP2 驱动（支持外部比较与内部 VDD 电压监测）
 * @note    1. 使能比较器后必须延时 >=10us 待输出稳定再清中断标志并开中断。
 *          2. CMP1/CMP2 中断均支持将芯片从休眠态唤醒。
 *          3. CMP_LV_SEL 数字滤波时间(关闭 / 1~1.5us)由 CONFIG 配置。
 ******************************************************************************/
#ifndef __SC8F096_CMP_H__
#define __SC8F096_CMP_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 正端输入选择 (CMPxPS) */
#define CMP_POS_VR          0x00U   /* 内部 VDD 电阻分压输出 VRx */
#define CMP_POS_PIN         0x40U   /* 外部端口 CMP1_+(RB1) / CMP2_+(RA1) */

/* 负端输入选择 (CMPxNS<2:0>) */
#define CMP_NEG_PIN0        0x00U   /* CMP1_0-(RB2) / CMP2_0-(RA2) */
#define CMP_NEG_PIN1        0x08U   /* CMP1_1-(RB4) / CMP2_1-(RB1) */
#define CMP_NEG_PIN2        0x10U   /* CMP1_2-(RB5) / CMP2_2-(RB0) */
#define CMP_NEG_PIN3        0x18U   /* CMP1_3-(RB1) / CMP2_3-(RA1) */
#define CMP_NEG_VR          0x20U   /* 内部 VDD 电阻分压输出 VRx */
#define CMP_NEG_BG_1V2      0x28U   /* 内部 1.2V Bandgap 基准 */

/* 中断触发边沿 (CMPxCON1.CMPxIM) */
#define CMP_INT_RISING      0x00U   /* 输出上升沿触发中断 */
#define CMP_INT_FALLING     0x80U   /* 输出下降沿触发中断 */

/* VDD 监测常用阈值（RBIASx_H/L + LVDSx<3:0>，配合正端=VR、负端=BG 1.2V）
 * 数值直接对应手册 13.3.3 节表格 */
#define CMP_VDD_4V80        0x15U   /* RBIAS=01, LVDS=0101 -> 4.80V */
#define CMP_VDD_4V27        0x00U   /* RBIAS=00, LVDS=0000 -> 4.27V */
#define CMP_VDD_4V00        0x23U   /* RBIAS=10, LVDS=0011 -> 4.00V */
#define CMP_VDD_3V60        0x17U   /* RBIAS=01, LVDS=0111 -> 3.60V */
#define CMP_VDD_3V20        0x03U   /* RBIAS=00, LVDS=0011 -> 3.20V */
#define CMP_VDD_3V00        0x27U   /* RBIAS=10, LVDS=0111 -> 3.00V */
#define CMP_VDD_2V74        0x05U   /* RBIAS=00, LVDS=0101 -> 2.74V */
#define CMP_VDD_2V56        0x06U   /* RBIAS=00, LVDS=0110 -> 2.56V */
#define CMP_VDD_2V40        0x07U   /* RBIAS=00, LVDS=0111 -> 2.40V */
#define CMP_VDD_2V22        0x1CU   /* RBIAS=01, LVDS=1100 -> 2.22V */
#define CMP_VDD_2V00        0x2FU   /* RBIAS=10, LVDS=1111 -> 2.00V */

/* 快捷宏 */
#define CMP1_GetOutput()    (CMP1OUT)
#define CMP2_GetOutput()    (CMP2OUT)
#define CMP1_ClearFlag()    do { CMP1IF = 0; } while (0)
#define CMP2_ClearFlag()    do { CMP2IF = 0; } while (0)

/* API 函数声明 */
void CMP1_Init(uint8_t pos_sel, uint8_t neg_sel, uint8_t out_en, uint8_t out_inv,
               uint8_t an_en, uint8_t rbias_lvds, uint8_t int_edge, uint8_t enable_int);
void CMP1_InitVddMonitor(uint8_t vdd_threshold, uint8_t int_edge, uint8_t enable_int);
void CMP1_DeInit(void);

void CMP2_Init(uint8_t pos_sel, uint8_t neg_sel, uint8_t out_en, uint8_t out_inv,
               uint8_t an_en, uint8_t rbias_lvds, uint8_t int_edge, uint8_t enable_int);
void CMP2_InitVddMonitor(uint8_t vdd_threshold, uint8_t int_edge, uint8_t enable_int);
void CMP2_DeInit(void);

#endif /* __SC8F096_CMP_H__ */
