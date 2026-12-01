/******************************************************************************
 * @file    sc8f096_exti.h
 * @brief   SC8F096 外部中断 (INT) 与 PORTA/PORTB 电平变化中断 (IOC) 驱动
 * @note    1. INT 引脚位置(RA0 或 RB0)由 CONFIG.INT_PORT_SEL 决定。
 *          2. PORTA 电平变化中断属于外设中断(PIE1.RAIE)，必须开启 PEIE=1。
 *          3. 中断服务中清除 RAIF/RBIF 前必须先读一次 PORTA/PORTB 解除不匹配。
 ******************************************************************************/
#ifndef __SC8F096_EXTI_H__
#define __SC8F096_EXTI_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

#define EXTI_EDGE_FALLING   0U  /* 下降沿触发 (INTEDG = 0) */
#define EXTI_EDGE_RISING    1U  /* 上升沿触发 (INTEDG = 1) */

/* 中断服务函数中安全清标志宏（先读端口锁存再清标志，防止二次重入） */
#define EXTI_ClearIntFlag() do { INTF = 0; } while (0)
#define EXTI_ClearPAFlag()  do { volatile uint8_t _d = PORTA; (void)_d; RAIF = 0; } while (0)
#define EXTI_ClearPBFlag()  do { volatile uint8_t _d = PORTB; (void)_d; RBIF = 0; } while (0)

/* API 函数声明 */
void EXTI_INT_Init(uint8_t edge, uint8_t enable_int);
void EXTI_INT_Enable(uint8_t enable);
void EXTI_PA_Init(uint8_t pin_mask, uint8_t enable_int);
void EXTI_PA_Disable(void);
void EXTI_PB_Init(uint8_t pin_mask, uint8_t enable_int);
void EXTI_PB_Disable(void);

#endif /* __SC8F096_EXTI_H__ */
