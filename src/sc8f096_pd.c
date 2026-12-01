/******************************************************************************
 * @file    sc8f096_pd.c
 * @brief   SC8F096 USB PD Sink 底层收发驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_PD
#include "../inc/sc8f096_pd.h"

/* 长度 0..30 表示完整包，特殊值表示空槽或 CRC 错。 */
#define PD_RX_EMPTY 0xFFU
#define PD_RX_BAD   0xFEU
static volatile uint8_t s_rx_state = PD_RX_EMPTY;
static volatile uint8_t s_rx_lost;
static volatile uint8_t s_packet[30];

void PD_RxIRQHandler(void)
{
    uint8_t i;
    uint8_t count;
    if (!PDRIF) { return; }
    PDRIF = 0;
    if (s_rx_state != PD_RX_EMPTY || !REC_S)
    {
        s_rx_lost = 1U;
        return;
    }
    count = (uint8_t)(PDCON1 & 0x1FU);
    if (CRC_RES || count > sizeof(s_packet))
    {
        s_rx_state = PD_RX_BAD;
        return;
    }
    for (i = 0U; i < count; i++)
    {
        PDADD = (uint8_t)((PDADD & 0xE0U) | i);
        s_packet[i] = PDRDATA;
    }
    /* 若复制期间新包到达，丢弃可能被覆盖的副本，下次处理新包。 */
    if (!REC_S || PDRIF) { s_rx_lost = 1U; }
    else { s_rx_state = count; }
}

/* 配置 CC0(RC2) 或 CC1(RC3) 下拉电阻与电压比较器 */
void PD_CC_Config(uint8_t cc_ch, uint8_t en_rd_5k1, uint8_t en_cmp, uint8_t en_hys, uint8_t vref_sel)
{
    uint8_t cfg;
    cfg = (uint8_t)(vref_sel & 0x0CU);
    if (en_cmp)    { cfg |= 0x20U; }
    if (en_hys)    { cfg |= 0x10U; }
    if (en_rd_5k1) { cfg |= 0x02U; }

    if (cc_ch == PD_CC0)
    {
        TRISC2 = 1;
        CC0CON = cfg;
    }
    else
    {
        TRISC3 = 1;
        CC1CON = cfg;
    }
}

uint8_t PD_CC_GetCmpOut(uint8_t cc_ch)
{
    return (cc_ch == PD_CC0) ? (CC0_CMPO ? 1U : 0U) : (CC1_CMPO ? 1U : 0U);
}

/* Type-C Sink 正反接检测（开启双路 5.1K Rd + 0.22V 比较器判断有效 CC 线） */
uint8_t PD_DetectAttach(void)
{
    PD_CC_Config(PD_CC0, 1U, 1U, 1U, PD_CC_VREF_0V22);
    PD_CC_Config(PD_CC1, 1U, 1U, 1U, PD_CC_VREF_0V22);
    SC_DELAY_US(10);

    if (CC0_CMPO && (!CC1_CMPO)) { return PD_CC0; }
    if (CC1_CMPO && (!CC0_CMPO)) { return PD_CC1; }
    return PD_CC_NONE;
}

/* 初始化 PD 为接收模式（自动确保 RGB 彩灯模块关闭） */
void PD_InitRx(uint8_t cc_ch, uint8_t en_rx_int)
{
    PDRIE = 0;
    s_rx_state = PD_RX_EMPTY;
    s_rx_lost = 0U;
    LEDCTR0   = 0;
    LEDSW_ADR = 0; /* 确保 0x19B 映射给 PDSDATA */

    PDSIE  = 0;
    PDCON1 = 0;
    PDCON0 = (uint8_t)(0x80U | ((cc_ch == PD_CC1) ? 0x08U : 0x00U)); /* PDEN=1, PD_MODE=0(RX) */
    PDRIF  = 0;

    if (en_rx_int)
    {
        PEIE  = 1;
        PDRIE = 1;
    }
}

/* 读取已接收完成的 PD SOP 数据包（先校验 CRC_RES，再按 PDCNT 逐字节读出） */
uint8_t PD_ReadRxPacket(uint8_t *buf, uint8_t max_len, uint8_t *out_len)
{
    uint8_t count;
    uint8_t i;
    uint8_t rx_ie;
    uint8_t lost;
    volatile uint8_t *dest;
    if (!out_len || (!buf && max_len)) { return SC_PARAM_ERR; }
    *out_len = 0U;
    rx_ie = PDRIE;
    PDRIE = 0;
    lost = s_rx_lost;
    s_rx_lost = 0U;
    if (rx_ie) { PDRIE = 1; }
    if (lost) { return SC_OVERFLOW; }

    /* 软件槽非空时归消费者，ISR 只记录新包丢失，直到此处释放。 */
    count = s_rx_state;
    if (count != PD_RX_EMPTY)
    {
        if ((!PDRIE || !PEIE || !GIE) && PDRIF)
        {
            PDRIF = 0;
            return SC_OVERFLOW;
        }
        if (count == PD_RX_BAD)
        {
            s_rx_state = PD_RX_EMPTY;
            return SC_ERR;
        }
        *out_len = count;
        if (count > max_len) { return SC_BUFFER_SMALL; }
        for (i = 0U; i < count; i++) { buf[i] = s_packet[i]; }
        s_rx_state = PD_RX_EMPTY;
        return SC_OK;
    }

    /* 中断能够派发时，硬件 RX 缓存由 ISR 独占。 */
    if ((PDRIE && PEIE && GIE) || !PDRIF) { return SC_BUSY; }
    PDRIF = 0;
    if (!REC_S) { return SC_OVERFLOW; }
    count = (uint8_t)(PDCON1 & 0x1FU);
    if (CRC_RES || count > sizeof(s_packet)) { return SC_ERR; }

    dest = buf;
    if (count > max_len) { dest = s_packet; }
    for (i = 0U; i < count; i++)
    {
        PDADD = (uint8_t)((PDADD & 0xE0U) | i);
        *dest++ = PDRDATA;
    }
    if (!REC_S || PDRIF) { return SC_OVERFLOW; }
    *out_len = count;
    if (count > max_len)
    {
        s_rx_state = count;
        return SC_BUFFER_SMALL;
    }
    return SC_OK;
}

/* 发送 2 字节（如 GoodCRC）或 6 字节（如 Request）PD 数据包，发送完切回接收态 */
uint8_t PD_SendPacket(uint8_t cc_ch, uint8_t ldo_1v1, const uint8_t *buf, uint8_t len_2_or_6)
{
    uint8_t  i;
    uint8_t  con0;
    uint8_t  rx_ie;
    uint16_t timeout;

    if (!buf || ((len_2_or_6 != 2U) && (len_2_or_6 != 6U)))
    {
        return SC_PARAM_ERR;
    }

    con0 = (uint8_t)(0x84U | (ldo_1v1 ? 0x40U : 0x00U) | ((cc_ch == PD_CC1) ? 0x08U : 0x00U));
    rx_ie = PDRIE;
    PDRIE = 0;
    if (PDRIF || (PDEN && !REC_S))
    {
        if (rx_ie) { PDRIE = 1; }
        return SC_BUSY; /* 先让应用读取已完成的包，或等待正在接收的包结束 */
    }
    PDCON0 = con0; /* 手册 22.4.3：先进入发送态，再写 6 字节发送缓存 */
    LEDSW_ADR = 0; /* 必须清 0 才能访问 PDSDATA */

    /* 1. 写入发送缓存 */
    PDCON1 = (uint8_t)(0x40U | ((len_2_or_6 == 6U) ? 0x20U : 0x00U)); /* PDSEN=1, SEND_SEL */
    for (i = 0U; i < len_2_or_6; i++)
    {
        PDADD   = (uint8_t)((i << 5) | (PDADD & 0x1FU));
        PDSDATA = buf[i];
    }
    PDSEN = 0;

    PDSIF = 0;
    SEND_ST = 1;

    timeout = 5000U;
    while (SEND_ST)
    {
        CLRWDT();
        if (--timeout == 0U) { SEND_ST = 0; break; }
    }
    PDSIF = 0;
    /* 检查空闲与切入 TX 之间仍可能恰好收完一包。报告损失，
     * 在恢复 RX 前清标志，避免清掉对端紧接着发来的应答。 */
    if (PDRIF)
    {
        s_rx_lost = 1U;
        PDRIF = 0;
    }
    PD_MODE = 0;
    if (rx_ie) { PDRIE = 1; }
    return timeout ? SC_OK : SC_TIMEOUT;
}

void PD_DeInit(void)
{
    PDRIE  = 0;
    PDSIE  = 0;
    PDCON0 = 0;
    PDCON1 = 0;
    PDRIF = 0;
    s_rx_state = PD_RX_EMPTY;
    s_rx_lost = 0U;
    CC0CON = 0;
    CC1CON = 0;
}

#endif /* SC_USE_PD */
