/******************************************************************************
 * @file    sc8f096_rgb.c
 * @brief   SC8F096 RGB 单总线彩灯驱动实现（带发送超时保护）
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_RGB
#include "../inc/sc8f096_rgb.h"

static uint8_t s_rgb_cfg = 0x80U;

/* 初始化 RGB 彩灯模块（调用前需将 CONFIG 所选 RA5 或 RB2 设为输出 TRIS=0） */
void RGB_Init(uint8_t timing_sel, uint8_t reset_sel)
{
    PDEN      = 0; /* 确保 PD 模块已关闭 */
    s_rgb_cfg = (uint8_t)(0x80U | (reset_sel & 0x08U) | (timing_sel & 0x06U));
    LEDCTR0   = s_rgb_cfg;
    LEDCTR1   = 0;
}

void RGB_DeInit(void)
{
    LEDCTR0 = 0;
    LEDCTR1 = 0;
}

/* 单次发送 1~30 字节（不足 30 字节部分自动填 0；带超时等待发送与 RESET 结束） */
uint8_t RGB_SendUpTo10(const uint8_t *buf, uint8_t byte_cnt)
{
    uint8_t  i;
    uint16_t timeout;
    if (!buf && byte_cnt) { return SC_PARAM_ERR; }
    if (byte_cnt > 30U) { byte_cnt = 30U; }

    LEDCTR0 = s_rgb_cfg; /* LEDSW=1, LEDSW_RT=0 */
    LEDCTR1 = 0x80U;     /* LEDSW_ADR=1, 地址=0 */
    for (i = 0U; i < 30U; i++)
    {
        PDSDATA = (i < byte_cnt) ? buf[i] : 0U;
        LEDCTR1++;
    }
    LEDSW_ADR = 0;

    LEDSW_ST = 1;
    timeout  = RGB_WAIT_TIMEOUT;
    while (LEDSW_ST)
    {
        CLRWDT();
        if (--timeout == 0U)
        {
            LEDSW_ST = 0;
            return SC_TIMEOUT;
        }
    }
    return SC_OK;
}

/* 流式发送任意数量字节（按 15 字节半缓存乒乓续写，支持 >10 颗灯，带超时保护） */
uint8_t RGB_SendStream(const uint8_t *buf, uint16_t total_bytes)
{
    uint16_t idx;
    uint16_t timeout;
    uint8_t  i;
    uint8_t  half;

    if (total_bytes <= 30U)
    {
        return RGB_SendUpTo10(buf, (uint8_t)total_bytes);
    }

    if (!buf) { return SC_PARAM_ERR; }

    /* 1. 开启重发模式并填满前 30 字节 */
    LEDCTR0 = (uint8_t)(s_rgb_cfg | 0x40U); /* LEDSW=1, LEDSW_RT=1 */
    LEDCTR1 = 0x80U;
    for (i = 0U; i < 30U; i++)
    {
        PDSDATA = buf[i];
        LEDCTR1++;
    }
    idx      = 30U;
    half     = 0U;
    LEDSW_ST = 1;

    /* 2. 乒乓续填剩余字节 */
    while (idx < total_bytes)
    {
        if (half == 0U)
        {
            timeout = RGB_WAIT_TIMEOUT;
            while (!IF_15)
            {
                CLRWDT();
                if (--timeout == 0U)
                {
                    LEDSW_ADR = 0;
                    LEDSW_RT  = 0;
                    LEDSW_ST  = 0;
                    return SC_TIMEOUT;
                }
            }
            IF_15   = 0;
            LEDCTR1 = 0x80U; /* 地址 0 */
            for (i = 0U; i < 15U; i++)
            {
                PDSDATA = (idx < total_bytes) ? buf[idx++] : 0U;
                LEDCTR1++;
            }
            half = 1U;
        }
        else
        {
            timeout = RGB_WAIT_TIMEOUT;
            while (!IF_30)
            {
                CLRWDT();
                if (--timeout == 0U)
                {
                    LEDSW_ADR = 0;
                    LEDSW_RT  = 0;
                    LEDSW_ST  = 0;
                    return SC_TIMEOUT;
                }
            }
            IF_30   = 0;
            LEDCTR1 = 0x8FU; /* 地址 15 */
            for (i = 0U; i < 15U; i++)
            {
                PDSDATA = (idx < total_bytes) ? buf[idx++] : 0U;
                LEDCTR1++;
            }
            half = 0U;
        }
    }

    /* 3. 不再清最后一个标志，硬件发完当前半区自动停止并输出 RESET 码 */
    timeout = RGB_WAIT_TIMEOUT;
    while (LEDSW_ST)
    {
        CLRWDT();
        if (--timeout == 0U)
        {
            LEDSW_ADR = 0;
            LEDSW_RT  = 0;
            LEDSW_ST  = 0;
            return SC_TIMEOUT;
        }
    }
    LEDSW_ADR = 0;
    LEDSW_RT  = 0;
    return SC_OK;
}

#endif /* SC_USE_RGB */
