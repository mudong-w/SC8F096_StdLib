/******************************************************************************
 * @file    sc8f096_lcd_led.c
 * @brief   SC8F096 硬件 LCD / LED 驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_LCD_LED
#include "../inc/sc8f096_lcd_led.h"

/*======================== LCD 模式 ========================*/
void LCD_Init(uint8_t com_sel, uint8_t clk_div_0_to_7, uint8_t clk_src,
              uint8_t bias, uint8_t res_sel, uint8_t fc_time,
              uint8_t com_mask, uint8_t seg0_mask, uint8_t seg1_mask, uint8_t seg2_mask)
{
    LCDCON0 = 0;

    /* 1. 将用到的 COM(RC0~5) 和 SEG(RA0~7, RB0~7, RD0~7) 全部设为输入态 */
    TRISC |= (uint8_t)(com_mask & 0x3FU);
    TRISA |= seg0_mask;
    TRISB |= seg1_mask;
    TRISD |= seg2_mask;

    /* 若用到 RC2(COM2) 或 RC3(COM3)，必须关闭默认 5.1K CC 下拉 */
    if (com_mask & 0x04U) { CC0_RD = 0; }
    if (com_mask & 0x08U) { CC1_RD = 0; }

    /* 2. 配置使能引脚 */
    COMEN  = (uint8_t)(com_mask & 0x3FU);
    SEGEN0 = seg0_mask;
    SEGEN1 = seg1_mask;
    SEGEN2 = seg2_mask;

    /* 3. 配置偏置、快充时间、时钟源与内部分压电阻 */
    LCDCON1 = (uint8_t)((bias & 0x40U) | (fc_time & 0x0CU) | (clk_src & 0x03U));
    LCDADD  = (uint8_t)(res_sel & 0x60U);

    /* 4. 使能 LCD 模块 */
    LCDCON0 = (uint8_t)(0x80U | (com_sel & 0x38U) | (clk_div_0_to_7 & 0x07U));
}

void LCD_WriteSeg(uint8_t seg_idx, uint8_t com_bits_6bit)
{
    uint8_t b2res;
    if (seg_idx > 23U) { return; }

    b2res   = (uint8_t)(LCDADD & 0x60U);
    LCDADD  = (uint8_t)(b2res | 0x80U | seg_idx); /* LCDCS=1 */
    LCDDATA = (uint8_t)(com_bits_6bit & 0x3FU);
    LCDCS   = 0;
}

void LCD_ClearAll(void)
{
    uint8_t i;
    uint8_t b2res;
    b2res = (uint8_t)(LCDADD & 0x60U);
    for (i = 0U; i < 24U; i++)
    {
        LCDADD  = (uint8_t)(b2res | 0x80U | i);
        LCDDATA = 0;
    }
    LCDCS = 0;
}

void LCD_DeInit(void)
{
    LCDCON0 = 0;
    COMEN   = 0;
    SEGEN0  = 0;
    SEGEN1  = 0;
    SEGEN2  = 0;
}

/*======================== LED 正反推模式 ========================*/
void LED_Init(uint8_t com_sel, uint8_t clk_div_0_to_7, uint8_t clk_src,
              uint8_t rb_led0_7_mask, uint8_t rc_led8_9_mask, uint8_t cur_level_0_to_31)
{
    uint8_t i;
    LCDCON0 = 0;

    /* 1. 手册 18.2 要求：用到的 LED0~9(RB0~7, RC0~1) 均须配置为输入态 */
    TRISB |= rb_led0_7_mask;
    TRISC |= (uint8_t)(rc_led8_9_mask & 0x03U);

    SEGEN1  = rb_led0_7_mask;
    COMEN   = (uint8_t)(rc_led8_9_mask & 0x03U);
    SEGEN3  = (uint8_t)((SEGEN3 & 0x07U) | ((cur_level_0_to_31 & 0x1FU) << 3));
    LCDCON1 = (uint8_t)(clk_src & 0x03U);

    /* 2. 先清空 10 行显存再开 LEDEN，防止上电瞬间闪烁随机乱码（内联清零不增栈深） */
    for (i = 0U; i < 10U; i++)
    {
        LCDADD   = (uint8_t)(0x80U | i);
        LCDDATA8 = 0;
        LCDDATA  = 0;
    }
    LCDCS = 0;

    /* 3. 使能 LED 硬件扫描 */
    LCDCON0 = (uint8_t)(0x40U | (com_sel & 0x38U) | (clk_div_0_to_7 & 0x07U)); /* LEDEN=1 */
}

void LED_SetCurrent(uint8_t cur_level_0_to_31)
{
    SEGEN3 = (uint8_t)((SEGEN3 & 0x07U) | ((cur_level_0_to_31 & 0x1FU) << 3));
}

/* 写入 1 行 9 位 LED 显存（严格遵循手册 18.7 顺序：地址 -> Bit8 -> Bit7..0） */
void LED_WriteRow(uint8_t row_0_to_9, uint16_t data_9bit)
{
    if (row_0_to_9 > 9U) { return; }
    LCDADD   = (uint8_t)(0x80U | row_0_to_9); /* LCDCS=1 */
    LCDDATA8 = (data_9bit & 0x0100U) ? 1 : 0;
    LCDDATA  = (uint8_t)(data_9bit & 0xFFU);
    LCDCS    = 0;
}

/* 读取 1 行 9 位 LED 显存（顺序：地址 -> 读 Bit7..0 -> 读 Bit8） */
uint16_t LED_ReadRow(uint8_t row_0_to_9)
{
    uint16_t val;
    if (row_0_to_9 > 9U) { return 0U; }
    LCDADD = (uint8_t)(0x80U | row_0_to_9);
    val    = (uint16_t)LCDDATA;
    if (LCDDATA8) { val |= 0x0100U; }
    LCDCS  = 0;
    return val;
}

void LED_ClearAll(void)
{
    uint8_t i;
    for (i = 0U; i < 10U; i++)
    {
        LCDADD   = (uint8_t)(0x80U | i);
        LCDDATA8 = 0;
        LCDDATA  = 0;
    }
    LCDCS = 0;
}

void LED_DeInit(void)
{
    LCDCON0 = 0;
    COMEN   = 0;
    SEGEN1  = 0;
}

#endif /* SC_USE_LCD_LED */
