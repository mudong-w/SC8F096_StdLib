/******************************************************************************
 * @file    sc8f096_gpio.c
 * @brief   SC8F096 GPIO 驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_GPIO
#include "../inc/sc8f096_gpio.h"

/* 安全初始化全部 I/O：关闭 RC2/RC3 默认下拉、全设为数字输出低（防悬空耗电） */
void GPIO_InitAllDefault(void)
{
    CC0CON = 0;
    CC1CON = 0;

    ANSEL0 = 0;
    ANSEL1 = 0;
    ANSEL2 = 0;
    ANSEL3 = 0;

    WPUA = 0; WPDA = 0;
    WPUB = 0; WPDB = 0;
    WPUC = 0; WPUD = 0;

    IOCA = 0; IOCB = 0;

    PORTA = 0; PORTB = 0; PORTC = 0; PORTD = 0;
    TRISA = 0; TRISB = 0; TRISC = 0; TRISD = 0;
}

/* 通用引脚配置函数（自动协调 ANSEL / WPU / WPD / TRIS） */
void GPIO_SetMode(uint8_t port, uint8_t pin_mask, uint8_t dir, uint8_t pull, uint8_t analog)
{
    uint8_t inv;
    inv = (uint8_t)(~pin_mask);

    switch (port)
    {
        case GPIO_PORTA:
            if (analog == GPIO_MODE_ANALOG)
            {
                WPUA   &= inv;
                WPDA   &= inv;
                ANSEL0 |= pin_mask;
                TRISA  |= pin_mask;
            }
            else
            {
                ANSEL0 &= inv;
                if (dir == GPIO_DIR_IN)
                {
                    TRISA |= pin_mask;
                    WPUA  &= inv;
                    WPDA  &= inv;
                    if (pull == GPIO_PULL_UP)        { WPUA |= pin_mask; }
                    else if (pull == GPIO_PULL_DOWN) { WPDA |= pin_mask; }
                }
                else
                {
                    WPUA  &= inv;
                    WPDA  &= inv;
                    TRISA &= inv;
                }
            }
            break;

        case GPIO_PORTB:
            if (analog == GPIO_MODE_ANALOG)
            {
                WPUB   &= inv;
                WPDB   &= inv;
                ANSEL1 |= pin_mask;
                TRISB  |= pin_mask;
            }
            else
            {
                ANSEL1 &= inv;
                if (dir == GPIO_DIR_IN)
                {
                    TRISB |= pin_mask;
                    WPUB  &= inv;
                    WPDB  &= inv;
                    if (pull == GPIO_PULL_UP)        { WPUB |= pin_mask; }
                    else if (pull == GPIO_PULL_DOWN) { WPDB |= pin_mask; }
                }
                else
                {
                    WPUB  &= inv;
                    WPDB  &= inv;
                    TRISB &= inv;
                }
            }
            break;

        case GPIO_PORTC:
            pin_mask &= 0x3FU;
            inv = (uint8_t)(~pin_mask);
            if (analog == GPIO_MODE_ANALOG)
            {
                WPUC   &= inv;
                ANSEL2 |= pin_mask;
                TRISC  |= pin_mask;
            }
            else
            {
                ANSEL2 &= inv;
                if (dir == GPIO_DIR_IN)
                {
                    TRISC |= pin_mask;
                    WPUC  &= inv;
                    if (pull == GPIO_PULL_UP) { WPUC |= pin_mask; }
                }
                else
                {
                    WPUC  &= inv;
                    TRISC &= inv;
                }
            }
            break;

        case GPIO_PORTD:
            if (analog == GPIO_MODE_ANALOG)
            {
                WPUD   &= inv;
                ANSEL3 |= pin_mask;
                TRISD  |= pin_mask;
            }
            else
            {
                ANSEL3 &= inv;
                if (dir == GPIO_DIR_IN)
                {
                    TRISD |= pin_mask;
                    WPUD  &= inv;
                    if (pull == GPIO_PULL_UP) { WPUD |= pin_mask; }
                }
                else
                {
                    WPUD  &= inv;
                    TRISD &= inv;
                }
            }
            break;

        default:
            break;
    }
}

void GPIO_Write(uint8_t port, uint8_t pin_mask, uint8_t level)
{
    uint8_t inv;
    inv = (uint8_t)(~pin_mask);
    switch (port)
    {
        case GPIO_PORTA: if (level) { PORTA |= pin_mask; } else { PORTA &= inv; } break;
        case GPIO_PORTB: if (level) { PORTB |= pin_mask; } else { PORTB &= inv; } break;
        case GPIO_PORTC: if (level) { PORTC |= (pin_mask & 0x3FU); } else { PORTC &= inv; } break;
        case GPIO_PORTD: if (level) { PORTD |= pin_mask; } else { PORTD &= inv; } break;
        default: break;
    }
}

void GPIO_Toggle(uint8_t port, uint8_t pin_mask)
{
    switch (port)
    {
        case GPIO_PORTA: PORTA ^= pin_mask; break;
        case GPIO_PORTB: PORTB ^= pin_mask; break;
        case GPIO_PORTC: PORTC ^= (pin_mask & 0x3FU); break;
        case GPIO_PORTD: PORTD ^= pin_mask; break;
        default: break;
    }
}

uint8_t GPIO_ReadPort(uint8_t port)
{
    switch (port)
    {
        case GPIO_PORTA: return PORTA;
        case GPIO_PORTB: return PORTB;
        case GPIO_PORTC: return (uint8_t)(PORTC & 0x3FU);
        case GPIO_PORTD: return PORTD;
        default:         return 0U;
    }
}

/* 扁平化实现（不再嵌套调用 GPIO_ReadPort，节省 1 级硬件堆栈） */
uint8_t GPIO_ReadPin(uint8_t port, uint8_t pin_mask)
{
    switch (port)
    {
        case GPIO_PORTA: return (uint8_t)((PORTA & pin_mask) ? 1U : 0U);
        case GPIO_PORTB: return (uint8_t)((PORTB & pin_mask) ? 1U : 0U);
        case GPIO_PORTC: return (uint8_t)(((PORTC & 0x3FU) & pin_mask) ? 1U : 0U);
        case GPIO_PORTD: return (uint8_t)((PORTD & pin_mask) ? 1U : 0U);
        default:         return 0U;
    }
}

/* 不使用 LED/LCD 扫描模块时，为 LED0~9(RB0~7, RC0~1) 开启高电平大电流输出 */
void GPIO_ConfigLedPinHighCurrent(uint8_t rb_mask, uint8_t rc01_mask, uint8_t cur_level)
{
    LCDEN  = 0;
    LEDEN  = 0;
    SEGEN1 = rb_mask;
    COMEN  = (uint8_t)((COMEN & 0xFCU) | (rc01_mask & 0x03U));
    SEGEN3 = (uint8_t)((SEGEN3 & 0x07U) | ((cur_level & 0x1FU) << 3));
}

#endif /* SC_USE_GPIO */
