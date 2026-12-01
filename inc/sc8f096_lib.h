/******************************************************************************
 * @file    sc8f096_lib.h
 * @brief   SC8F096 标准外设库总头文件（用户源码仅需包含此文件即可）
 ******************************************************************************/
#ifndef __SC8F096_LIB_H__
#define __SC8F096_LIB_H__

#include "sc8f096_conf.h"

#if SC_USE_SYS
#include "sc8f096_sys.h"
#endif
#if SC_USE_GPIO
#include "sc8f096_gpio.h"
#endif
#if SC_USE_EXTI
#include "sc8f096_exti.h"
#endif
#if SC_USE_TIM
#include "sc8f096_tim.h"
#endif
#if SC_USE_PWM
#include "sc8f096_pwm.h"
#endif
#if SC_USE_ADC
#include "sc8f096_adc.h"
#endif
#if SC_USE_EEPROM
#include "sc8f096_eeprom.h"
#endif
#if SC_USE_UART
#include "sc8f096_uart.h"
#endif
#if SC_USE_I2C
#include "sc8f096_i2c.h"
#endif
#if SC_USE_CMP
#include "sc8f096_cmp.h"
#endif
#if SC_USE_OPA
#include "sc8f096_opa.h"
#endif
#if SC_USE_LCD_LED
#include "sc8f096_lcd_led.h"
#endif
#if SC_USE_RGB
#include "sc8f096_rgb.h"
#endif
#if SC_USE_TOUCH
#include "sc8f096_touch.h"
#endif
#if SC_USE_QC
#include "sc8f096_qc.h"
#endif
#if SC_USE_PD
#include "sc8f096_pd.h"
#endif

#endif /* __SC8F096_LIB_H__ */
