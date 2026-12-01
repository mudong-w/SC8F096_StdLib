/******************************************************************************
 * @file    sc8f096_lcd_led.h
 * @brief   SC8F096 硬件 LCD (6x24) 与 正反推 LED (10x9) 驱动模块
 * @note    1. LCD 与 LED 共用控制寄存器，同一时间只能开启其中一种模式。
 *          2. 用作 LCD(COM/SEG) 或 LED(LED0~9) 的引脚必须全部设为输入态(TRIS=1)。
 *          3. 若 RC2/RC3 用作 COM2/COM3，初始化会自动关闭 CC0_RD/CC1_RD 下拉。
 *          4. LED 9 位显存写入必须严格按：LCDADD -> SEGEN3.LCDDATA8 -> LCDDATA。
 ******************************************************************************/
#ifndef __SC8F096_LCD_LED_H__
#define __SC8F096_LCD_LED_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 时钟源选择 (LCDCON1.LCDF<1:0>) */
#define LCDLED_CLK_HSI      0x00U   /* 16MHz FHSI */
#define LCDLED_CLK_LSI      0x02U   /* 32kHz FLSI（支持休眠点屏） */
#define LCDLED_CLK_LSE      0x03U   /* 32.768kHz FLSE（支持休眠点屏） */

/* LCD COM 数量选择 (LCDCON0.COMSEL<2:0>) */
#define LCD_COM_2           0x00U
#define LCD_COM_3           0x08U
#define LCD_COM_4           0x10U
#define LCD_COM_5           0x18U
#define LCD_COM_6           0x20U

/* LED COM(引脚) 数量选择 (LCDCON0.COMSEL<2:0>) */
#define LED_COM_3           0x00U
#define LED_COM_4           0x08U
#define LED_COM_5           0x10U
#define LED_COM_6           0x18U
#define LED_COM_7           0x20U
#define LED_COM_8           0x28U
#define LED_COM_9           0x30U
#define LED_COM_10          0x38U

/* LCD 偏置电压 (LCDCON1.BIAS) */
#define LCD_BIAS_1_2        0x00U   /* 1/2 Bias */
#define LCD_BIAS_1_3        0x40U   /* 1/3 Bias */

/* LCD 内部分压电阻 (LCDADD.B2RES<1:0>) */
#define LCD_RES_10K         0x00U
#define LCD_RES_50K         0x20U
#define LCD_RES_200K_FC     0x40U   /* 200K + 自动快速充电（推荐休眠点屏） */
#define LCD_RES_900K_FC     0x60U   /* 900K + 自动快速充电（超低功耗休眠） */

/* LCD 快速充电时间 (LCDCON1.FCCTLM<1:0>) */
#define LCD_FC_1_8          0x00U   /* 1/8  COM 周期 */
#define LCD_FC_1_16         0x04U   /* 1/16 COM 周期 */
#define LCD_FC_1_32         0x08U   /* 1/32 COM 周期 */
#define LCD_FC_1_64         0x0CU   /* 1/64 COM 周期 */

/*---- LCD 模式 API ----*/
void     LCD_Init(uint8_t com_sel, uint8_t clk_div_0_to_7, uint8_t clk_src,
                  uint8_t bias, uint8_t res_sel, uint8_t fc_time,
                  uint8_t com_mask, uint8_t seg0_mask, uint8_t seg1_mask, uint8_t seg2_mask);
void     LCD_WriteSeg(uint8_t seg_idx, uint8_t com_bits_6bit);
void     LCD_ClearAll(void);
void     LCD_DeInit(void);

/*---- LED 正反推模式 API ----*/
void     LED_Init(uint8_t com_sel, uint8_t clk_div_0_to_7, uint8_t clk_src,
                  uint8_t rb_led0_7_mask, uint8_t rc_led8_9_mask, uint8_t cur_level_0_to_31);
void     LED_SetCurrent(uint8_t cur_level_0_to_31);
void     LED_WriteRow(uint8_t row_0_to_9, uint16_t data_9bit);
uint16_t LED_ReadRow(uint8_t row_0_to_9);
void     LED_ClearAll(void);
void     LED_DeInit(void);

#endif /* __SC8F096_LCD_LED_H__ */
