/******************************************************************************
 * @file    sc8f096_tim.h
 * @brief   SC8F096 TIMER0 (8位) / TIMER1 (16位) / TIMER2 (8位自动重载) 驱动
 * @note    1. TIMER0 与 WDT 共用预分频器；T0_DIV_1 会把预分频器分配给 WDT。
 *          2. TIMER1 内部时钟源为 FSYS（非 FCPU）；异步 LSE 模式支持休眠唤醒。
 *          3. TIMER2 时钟源为 FSYS/4 或 FLSE/4（LSE 模式支持休眠唤醒）。
 ******************************************************************************/
#ifndef __SC8F096_TIM_H__
#define __SC8F096_TIM_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/*---- TIMER0 配置常量 ----*/
#define TIM0_CLK_FCPU       0U  /* 内部指令周期 FCPU */
#define TIM0_CLK_T0CKI_RISE 1U  /* 外部 T0CKI 上升沿 */
#define TIM0_CLK_T0CKI_FALL 2U  /* 外部 T0CKI 下降沿 */
#define TIM0_CLK_LSE        3U  /* 外部 32.768kHz LSE（可休眠唤醒） */

#define TIM0_DIV_2          0x00U
#define TIM0_DIV_4          0x01U
#define TIM0_DIV_8          0x02U
#define TIM0_DIV_16         0x03U
#define TIM0_DIV_32         0x04U
#define TIM0_DIV_64         0x05U
#define TIM0_DIV_128        0x06U
#define TIM0_DIV_256        0x07U
#define TIM0_DIV_1          0x80U   /* 旁路预分频器 (PSA=1 分配给 WDT) */

/*---- TIMER1 配置常量 ----*/
#define TIM1_CLK_FSYS       0U  /* 内部系统时钟 FSYS */
#define TIM1_CLK_T1CKI_SYNC 1U  /* 外部 T1CKI 同步计数 */
#define TIM1_CLK_T1CKI_ASYNC 2U /* 外部 T1CKI 异步计数（可休眠唤醒） */
#define TIM1_CLK_LSE_ASYNC  3U  /* 外部 32.768kHz LP 振荡器异步模式 */

#define TIM1_DIV_1          0x00U
#define TIM1_DIV_2          0x10U
#define TIM1_DIV_4          0x20U
#define TIM1_DIV_8          0x30U

/*---- TIMER2 配置常量 ----*/
#define TIM2_CLK_FSYS_DIV4  0x00U   /* 内部 FSYS/4 */
#define TIM2_CLK_LSE_DIV4   0x80U   /* 外部 FLSE/4（休眠可继续计数唤醒） */

#define TIM2_PRE_1          0x00U
#define TIM2_PRE_4          0x01U
#define TIM2_PRE_16         0x02U

/* 晶振起振等待预算（ms），按实板低温/电压最差情况调整。 */
#ifndef TIM1_LSE_STARTUP_MS
#define TIM1_LSE_STARTUP_MS 1000U
#endif
#if TIM1_LSE_STARTUP_MS < 1 || TIM1_LSE_STARTUP_MS > 65535UL
#error "TIM1_LSE_STARTUP_MS must be 1..65535"
#endif

/* 传给 TIM2_Init 的自然分频比 1..16，在写寄存器时统一编码。 */
#define TIM2_POST(n)        ((uint8_t)(n))

/* 零开销中断与启停宏 */
#define TIM0_ClearFlag()    do { T0IF = 0; } while (0)
#define TIM1_Start()        do { TMR1ON = 1; } while (0)
#define TIM1_Stop()         do { TMR1ON = 0; } while (0)
#define TIM1_ClearFlag()    do { TMR1IF = 0; } while (0)
#define TIM2_Start()        do { TMR2ON = 1; } while (0)
#define TIM2_Stop()         do { TMR2ON = 0; } while (0)
#define TIM2_ClearFlag()    do { TMR2IF = 0; } while (0)

/* API 函数声明 */
/* 返回 SC_OK、SC_PARAM_ERR 或 SC_BUSY（WDT 已申请共享分频器）。 */
uint8_t  TIM0_Init(uint8_t clk_src, uint8_t div_sel, uint8_t init_val, uint8_t enable_int);
/* 关闭 Timer0 溢出中断并释放分频申请；硬件仍可计数。 */
void     TIM0_DeInit(void);
void     TIM0_Reload(uint8_t init_val);

/* LSE 模式等待 TIM1_LSE_STARTUP_MS 后开始计数，其他时钟源立即启动。 */
void     TIM1_Init(uint8_t clk_src, uint8_t div_sel, uint16_t init_val, uint8_t enable_int);
void     TIM1_ConfigGate(uint8_t gate_en, uint8_t active_high);
void     TIM1_SetCount(uint16_t val);
void     TIM1_ReloadAdd(uint16_t init_val);
uint16_t TIM1_GetCount(void);

/* 由随库 ISR 模板提供，每次 TIMER2 中断加一；1ms 配置下单位为 ms。 */
uint16_t TIM2_GetTick(void);
void     TIM2_Init(uint8_t clk_src, uint8_t pre_div, uint8_t post_div_1_to_16, uint8_t pr2_val, uint8_t enable_int);

#endif /* __SC8F096_TIM_H__ */
