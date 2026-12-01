/******************************************************************************
 * @file    sc8f096_gpio.h
 * @brief   SC8F096 通用 GPIO 方向、上下拉、模拟输入与 LED 引脚大电流驱动
 * @note    1. 复位后 RC2(CC0)/RC3(CC1) 默认开启 5.1K 下拉（CC0_RD=1, CC1_RD=1），
 *             普通 IO 使用前务必调用 GPIO_InitAllDefault() 或 GPIO_DisableCCPullDown()。
 *          2. 仅 PORTA/PORTB 支持内部下拉（WPDA/WPDB），PORTC/PORTD 仅支持内部上拉。
 *          3. RMW 提醒：SC8F096 无独立输出锁存器 LATx，若同一端口同时存在主循环输出脚
 *             与中断翻转输出脚，操作 PORTx 时请短时关中断或使用软件影子变量。
 ******************************************************************************/
#ifndef __SC8F096_GPIO_H__
#define __SC8F096_GPIO_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 端口编号 */
#define GPIO_PORTA          0U
#define GPIO_PORTB          1U
#define GPIO_PORTC          2U  /* 仅 RC0~RC5 有效 */
#define GPIO_PORTD          3U

/* 引脚位掩码（可按位或组合） */
#define GPIO_PIN_0          0x01U
#define GPIO_PIN_1          0x02U
#define GPIO_PIN_2          0x04U
#define GPIO_PIN_3          0x08U
#define GPIO_PIN_4          0x10U
#define GPIO_PIN_5          0x20U
#define GPIO_PIN_6          0x40U
#define GPIO_PIN_7          0x80U
#define GPIO_PIN_ALL        0xFFU

/* 方向配置 */
#define GPIO_DIR_OUT        0U  /* 推挽输出 (TRIS = 0) */
#define GPIO_DIR_IN         1U  /* 高阻输入 (TRIS = 1) */

/* 上下拉配置（仅数字输入态有效） */
#define GPIO_PULL_NONE      0U
#define GPIO_PULL_UP        1U  /* 内部弱上拉 (WPU = 1) */
#define GPIO_PULL_DOWN      2U  /* 内部弱下拉 (仅 PORTA/PORTB 支持) */

/* 数字 / 模拟模式 */
#define GPIO_MODE_DIGITAL   0U  /* 数字 IO (ANSEL = 0) */
#define GPIO_MODE_ANALOG    1U  /* 模拟输入 (ANSEL = 1, 自动置输入并关上下拉) */

/* LED0~9(RB0~7, RC0~1) 非扫描模式下高电平大电流档位 (0~30=0~30mA, 31=45mA) */
#define GPIO_HCUR_45MA      31U

/* 零开销快速宏（中断或高频翻转/读取推荐使用，不占硬件堆栈） */
#define GPIO_DisableCCPullDown()    do { CC0CON = 0; CC1CON = 0; } while (0)
#define GPIO_SetHighA(mask)         do { PORTA |= (uint8_t)(mask); } while (0)
#define GPIO_SetLowA(mask)          do { PORTA &= (uint8_t)(~(mask)); } while (0)
#define GPIO_ToggleA(mask)          do { PORTA ^= (uint8_t)(mask); } while (0)
#define GPIO_ReadA(mask)            ((uint8_t)((PORTA & (uint8_t)(mask)) ? 1U : 0U))
#define GPIO_SetHighB(mask)         do { PORTB |= (uint8_t)(mask); } while (0)
#define GPIO_SetLowB(mask)          do { PORTB &= (uint8_t)(~(mask)); } while (0)
#define GPIO_ToggleB(mask)          do { PORTB ^= (uint8_t)(mask); } while (0)
#define GPIO_ReadB(mask)            ((uint8_t)((PORTB & (uint8_t)(mask)) ? 1U : 0U))
#define GPIO_SetHighC(mask)         do { PORTC |= (uint8_t)((mask) & 0x3FU); } while (0)
#define GPIO_SetLowC(mask)          do { PORTC &= (uint8_t)(~(mask)); } while (0)
#define GPIO_ToggleC(mask)          do { PORTC ^= (uint8_t)((mask) & 0x3FU); } while (0)
#define GPIO_ReadC(mask)            ((uint8_t)((PORTC & (uint8_t)(mask)) ? 1U : 0U))
#define GPIO_SetHighD(mask)         do { PORTD |= (uint8_t)(mask); } while (0)
#define GPIO_SetLowD(mask)          do { PORTD &= (uint8_t)(~(mask)); } while (0)
#define GPIO_ToggleD(mask)          do { PORTD ^= (uint8_t)(mask); } while (0)
#define GPIO_ReadD(mask)            ((uint8_t)((PORTD & (uint8_t)(mask)) ? 1U : 0U))

/* API 函数声明 */
void    GPIO_InitAllDefault(void);
void    GPIO_SetMode(uint8_t port, uint8_t pin_mask, uint8_t dir, uint8_t pull, uint8_t analog);
void    GPIO_Write(uint8_t port, uint8_t pin_mask, uint8_t level);
void    GPIO_Toggle(uint8_t port, uint8_t pin_mask);
uint8_t GPIO_ReadPort(uint8_t port);
uint8_t GPIO_ReadPin(uint8_t port, uint8_t pin_mask);
void    GPIO_ConfigLedPinHighCurrent(uint8_t rb_mask, uint8_t rc01_mask, uint8_t cur_level);

#endif /* __SC8F096_GPIO_H__ */
