/******************************************************************************
 * @file    sc8f096_pwm.h
 * @brief   SC8F096 5 路 10 位 PWM 模块驱动（含死区互补与极性控制）
 * @note    1. PWM 时钟固定取自 FHSI(16MHz)，不受 OSCCON 系统分频影响。
 *          2. 周期 = (PWMT + 1) * THSI * CLKDIV；脉宽 = (PWMD + 1) * THSI * CLKDIV。
 *          3. 即使占空比寄存器写 0 仍有 1 个计数脉宽；如需常低，调用 PWM_Stop()。
 *          4. PWM4 拥有独立周期，但不能产生 PWMIF 中断（仅 PWM0~3 支持中断）。
 ******************************************************************************/
#ifndef __SC8F096_PWM_H__
#define __SC8F096_PWM_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* PWM 通道号 */
#define PWM_CH0             0U
#define PWM_CH1             1U
#define PWM_CH2             2U
#define PWM_CH3             3U
#define PWM_CH4             4U

/* PWM 通道掩码 */
#define PWM_MASK_CH0        0x01U
#define PWM_MASK_CH1        0x02U
#define PWM_MASK_CH2        0x04U
#define PWM_MASK_CH3        0x08U
#define PWM_MASK_CH4        0x10U

/* PWM 时钟分频（PWMCON0.CLKDIV<2:0>，基于 16MHz FHSI） */
#define PWM_CLK_DIV1        0x00U   /* 16MHz   */
#define PWM_CLK_DIV2        0x20U   /* 8MHz    */
#define PWM_CLK_DIV4        0x40U   /* 4MHz    */
#define PWM_CLK_DIV8        0x60U   /* 2MHz    */
#define PWM_CLK_DIV16       0x80U   /* 1MHz    */
#define PWM_CLK_DIV32       0xA0U   /* 500kHz  */
#define PWM_CLK_DIV64       0xC0U   /* 250kHz  */
#define PWM_CLK_DIV128      0xE0U   /* 125kHz  */

/* PWM 引脚分组选择（PWMCON1.PWMIO_SEL<1:0>） */
#define PWM_GROUP_D         0x00U   /* RB0/1/3/4/2 或 RD0~4 (由 CONFIG.PWMD_PORT_SEL 选) */
#define PWM_GROUP_C         0x40U   /* RA5, RB7, RB6, RB5, RB4 */
#define PWM_GROUP_B         0x80U   /* RA0, RA1, RA2, RB2, RB1 */
#define PWM_GROUP_A         0xC0U   /* RA0, RA1, RA2, RA3, RA4 */

/* 死区时钟分频（PWMCON1.DT_DIV<1:0>，基于 16MHz FHSI） */
#define PWM_DT_DIV1         0x00U   /* 步进 62.5ns */
#define PWM_DT_DIV2         0x01U   /* 步进 125ns  */
#define PWM_DT_DIV4         0x02U   /* 步进 250ns  */
#define PWM_DT_DIV8         0x03U   /* 步进 500ns  */

#define PWM_ClearFlag()     do { PWMIF = 0; } while (0)

/* API 函数声明 */
void PWM_InitBase(uint8_t group, uint8_t clk_div, uint16_t period_0_to_3, uint16_t period_4);
void PWM_SetPeriod03(uint16_t period_10bit);
void PWM_SetPeriod4(uint16_t period_10bit);
void PWM_SetDuty(uint8_t ch, uint16_t duty_10bit);
void PWM_SetPolarity(uint8_t invert_mask);
void PWM_ConfigDeadTime(uint8_t dt_div, uint8_t en_01, uint8_t dt01_6bit, uint8_t en_23, uint8_t dt23_6bit);
void PWM_Start(uint8_t ch_mask);
void PWM_Stop(uint8_t ch_mask);
void PWM_EnableInt(uint8_t enable);

#endif /* __SC8F096_PWM_H__ */
