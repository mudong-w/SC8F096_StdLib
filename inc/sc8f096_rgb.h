/******************************************************************************
 * @file    sc8f096_rgb.h
 * @brief   SC8F096 硬件 RGB 单总线彩灯驱动（WS2812/SK6812 归零码）
 * @note    1. LED_DAT 引脚(RA5 或 RB2)由 CONFIG.LED_DAT_PORT 选择，须设为输出。
 *          2. 与 PD 模块共用 30 字节物理缓存及 0x19B(PDSDATA)，严禁同时使用！
 *          3. 单次最多直发 30 字节(10 颗灯)；超过 10 颗用 RGB_SendStream 乒乓续发。
 ******************************************************************************/
#ifndef __SC8F096_RGB_H__
#define __SC8F096_RGB_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 码元时序选择 (LEDCTR0.LEDSW_CKSEL<1:0>) */
/* 每个等待点单独计数，单位为循环次数。 */
#ifndef RGB_WAIT_TIMEOUT
#define RGB_WAIT_TIMEOUT    60000U
#endif
#if RGB_WAIT_TIMEOUT < 1 || RGB_WAIT_TIMEOUT > 65535UL
#error "RGB_WAIT_TIMEOUT must fit a nonzero uint16_t"
#endif

#define RGB_TIMING_0        0x00U   /* T0H=312.5ns T0L=625ns  | T1H=625ns  T1L=312.5ns */
#define RGB_TIMING_1        0x02U   /* T0H=250ns   T0L=1000ns | T1H=875ns  T1L=375ns   */
#define RGB_TIMING_2        0x04U   /* T0H=312.5ns T0L=875ns  | T1H=875ns  T1L=875ns   */
#define RGB_TIMING_3        0x06U   /* T0H=500ns   T0L=2000ns | T1H=2000ns T1L=500ns   */

/* RESET 复位低电平时间 (LEDCTR0.RESET_T) */
#define RGB_RESET_100US     0x00U
#define RGB_RESET_300US     0x08U

void    RGB_Init(uint8_t timing_sel, uint8_t reset_sel);
void    RGB_DeInit(void);
/* 非零长度时 buf 必填，空指针返回 SC_PARAM_ERR。零长度仍发送 30 个零字节。 */
uint8_t RGB_SendUpTo10(const uint8_t *buf, uint8_t byte_cnt);
uint8_t RGB_SendStream(const uint8_t *buf, uint16_t total_bytes);

#endif /* __SC8F096_RGB_H__ */
