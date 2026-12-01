/******************************************************************************
 * @file    sc8f096_sys.h
 * @brief   SC8F096 系统时钟、看门狗(WDT)、复位源、全局中断与低功耗休眠驱动
 ******************************************************************************/
#ifndef __SC8F096_SYS_H__
#define __SC8F096_SYS_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 系统时钟频率选择（OSCCON.IRCF<2:0>，基于内部 16MHz HSI） */
#define SYS_CLK_16M         0x70U   /* FHSI / 1  = 16MHz */
#define SYS_CLK_8M          0x60U   /* FHSI / 2  = 8MHz  */
#define SYS_CLK_4M          0x50U   /* FHSI / 4  = 4MHz (复位默认) */
#define SYS_CLK_2M          0x40U   /* FHSI / 8  = 2MHz  */
#define SYS_CLK_1M          0x30U   /* FHSI / 16 = 1MHz  */
#define SYS_CLK_500K        0x20U   /* FHSI / 32 = 500KHz */
#define SYS_CLK_250K        0x10U   /* FHSI / 64 = 250KHz */
#define SYS_CLK_32K_LSI     0x00U   /* 内部低速 32KHz LSI */

/* WDT 后分频比（OPTION_REG.PS<2:0>，需配合 PSA=1 分配给 WDT）
 * 基础周期 16ms；若 CONFIG.WDT_DIV=ENABLE，实际周期再乘以 3 */
#define WDT_DIV_1           0x00U   /* 16ms   (WDT_DIV=EN: 48ms)   */
#define WDT_DIV_2           0x01U   /* 32ms   (WDT_DIV=EN: 96ms)   */
#define WDT_DIV_4           0x02U   /* 64ms   (WDT_DIV=EN: 192ms)  */
#define WDT_DIV_8           0x03U   /* 128ms  (复位默认, EN: 384ms) */
#define WDT_DIV_16          0x04U   /* 256ms  (WDT_DIV=EN: 768ms)  */
#define WDT_DIV_32          0x05U   /* 512ms  (WDT_DIV=EN: 1.536s) */
#define WDT_DIV_64          0x06U   /* 1.024s (WDT_DIV=EN: 3.072s) */
#define WDT_DIV_128         0x07U   /* 2.048s (WDT_DIV=EN: 6.144s) */

/* 复位原因枚举（由 STATUS.TO / STATUS.PD 判定） */
#define SYS_RST_POR         0U      /* 上电复位 (TO=1, PD=1) */
#define SYS_RST_WDT_RUN     1U      /* 非休眠态 WDT 溢出复位 (TO=0, PD=1) */
#define SYS_RST_WDT_SLEEP   2U      /* 休眠态 WDT 溢出唤醒/复位 (TO=0, PD=0) */
#define SYS_RST_WAKE_INT    3U      /* 休眠态中断唤醒 (TO=1, PD=0) */

#define SYS_SLEEP_SKIPPED   4U      /* 已有唤醒中断待决，SLEEP 作为 NOP 执行 */

/* 常用内联控制宏（零堆栈开销） */
#define SYS_FeedWDT()       CLRWDT()
#define SYS_EnableGIE()     do { GIE = 1; } while (0)
#define SYS_DisableGIE()    do { while (GIE) { GIE = 0; } } while (0)
#define SYS_EnablePEIE()    do { PEIE = 1; } while (0)
#define SYS_DisablePEIE()   do { PEIE = 0; } while (0)
#define SYS_EnableAllInt()  do { PEIE = 1; GIE = 1; } while (0)

/* API 函数声明 */
void    SYS_SetClock(uint8_t clk_sel);
/* 初始化阶段调用。Timer0 独占分频时，申请 WDT 多倍分频返回 SC_BUSY，寄存器保持原值。 */
uint8_t SYS_WDT_Config(uint8_t sw_enable, uint8_t div_sel);
void    SYS_WDT_Disable(void);
/* 启动时在第一次喂狗前调用；SYS_EnterSleep 返回后读取最近一次唤醒快照。 */
uint8_t SYS_GetResetReason(void);
/* 释放 Timer0 的分频申请；单独关 T0IE 仍保留申请。唤醒后按需重新初始化 Timer0。 */
void    SYS_DisableAllPeripherals(void);
/* disable_wdt=1 时唤醒后 SWDTEN 仍为 0。按需调用 SYS_WDT_Config 重新开启；
 * CONFIG 强制使能的硬件看门狗仍运行。GIE 始终恢复为进入前的值。 */
void    SYS_EnterSleep(uint8_t disable_wdt);
void    SYS_DelayMs(uint16_t ms);

#endif /* __SC8F096_SYS_H__ */
