/******************************************************************************
 * @file    sc8f096_conf.h
 * @brief   SC8F096 标准外设库全局配置与模块裁剪开关
 * @note    1. 通过下方 SC_USE_xxx 宏按需开关外设模块，设为 0 时不占用 ROM/RAM。
 *          2. _XTAL_FREQ 需与系统主频一致（用于 SC_DELAY_US / SC_DELAY_MS）。
 *          3. 注意：RGB 彩灯驱动与 PD 模块共用 30 字节硬件缓存，不能同时使能。
 ******************************************************************************/
#ifndef __SC8F096_CONF_H__
#define __SC8F096_CONF_H__

#pragma warning disable 752
#pragma warning disable 373

#include <sc.h>
#include <stdint.h>

/*=============================================================================
 * 1. 系统时钟参数配置（用于内置 __delay_us / __delay_ms）
 *    注：_XTAL_FREQ 为运行延时时的系统主频；SC_FCPU_DIV 与工程 CONFIG 同步
 *============================================================================*/
#ifndef _XTAL_FREQ
#define _XTAL_FREQ          16000000UL
#endif
#ifndef SC_FCPU_DIV
#define SC_FCPU_DIV         4U
#endif
#if SC_FCPU_DIV != 4 && SC_FCPU_DIV != 2
#error "SC_FCPU_DIV must match the CONFIG instruction divider (2 or 4)"
#endif
/* XC8 内置延时按 4T 计算；2T 下同一时间需要两倍指令周期。 */
#define SC_DELAY_US(us)     __delay_us((us) * (4UL / SC_FCPU_DIV))
#define SC_DELAY_MS(ms)     __delay_ms((ms) * (4UL / SC_FCPU_DIV))

/*=============================================================================
 * 2. 外设模块裁剪开关（1 = 启用该模块，0 = 裁剪不编译）
 *============================================================================*/
#define SC_USE_SYS          1   /* 系统时钟 / WDT / 复位源 / 休眠 / 延时 */
#define SC_USE_GPIO         1   /* GPIO 方向 / 电平 / 上下拉 / 模拟 / 大电流 */
#define SC_USE_EXTI         1   /* INT 外部中断 & PORTA/PORTB 电平变化中断 */
#define SC_USE_TIM          1   /* TIMER0 / TIMER1 / TIMER2（含 32.768K LSE） */
#define SC_USE_PWM          1   /* 5 路 10 位 PWM（含互补死区与极性控制） */
#define SC_USE_ADC          1   /* 12/10 位 ADC（30 通道 + OPA + 1.2V 反算 VDD） */
#define SC_USE_EEPROM       1   /* 256 字程序 EEPROM 读写 & 8K ROM 只读 */
/* 0 裁剪 UART0 软件队列；非零时容量为 N-1，索引按 2 的幂回绕。 */
#ifndef SC_UART0_RX_QUEUE_SIZE
#define SC_UART0_RX_QUEUE_SIZE 16U
#endif
#if SC_UART0_RX_QUEUE_SIZE != 0 && (SC_UART0_RX_QUEUE_SIZE < 2 || SC_UART0_RX_QUEUE_SIZE > 64 || (SC_UART0_RX_QUEUE_SIZE & (SC_UART0_RX_QUEUE_SIZE - 1)))
#error "SC_UART0_RX_QUEUE_SIZE must be zero or a power of two from 2 to 64"
#endif

#define SC_USE_UART         1   /* USART0 & USART1 异步/同步通信 */
#define SC_USE_I2C          1   /* 硬件 I2C 主机 / 从机 */
#define SC_USE_CMP          1   /* 比较器 CMP1 & CMP2（含内部 VDD 分压监测） */
#define SC_USE_OPA          1   /* 运算放大器 OPA（含软件自动失调调零） */
#define SC_USE_LCD_LED      1   /* 硬件 LCD(6x24) & LED(10x9 正反推) 驱动 */
#define SC_USE_RGB          1   /* RGB 单总线彩灯驱动（与 PD 互斥！） */
#define SC_USE_TOUCH        1   /* 15 路电容触摸按键原始值采集 */
#define SC_USE_QC           1   /* QC 快充 DP/DM 电压输出控制 */
#define SC_USE_PD           0   /* USB PD Sink 收发器（与 RGB 互斥，用时置 1 且关 RGB） */

/*=============================================================================
 * 3. 编译期硬件互斥检查
 *============================================================================*/
#if (SC_USE_RGB && SC_USE_PD)
#error "SC8F096 Hardware Conflict: SC_USE_RGB and SC_USE_PD share the 30-byte buffer!"
#endif

/*=============================================================================
 * 4. 通用返回状态码
 *============================================================================*/
#define SC_OK               0U
#define SC_ERR              1U
#define SC_TIMEOUT          2U
#define SC_BUSY             3U
#define SC_PARAM_ERR        4U
#define SC_BUFFER_SMALL     5U  /* *out_len 给出所需容量，可重试 */
#define SC_OVERFLOW         6U  /* 接收过程中有数据丢失 */

#endif /* __SC8F096_CONF_H__ */
