/******************************************************************************
 * @file    sc8f096_i2c.c
 * @brief   SC8F096 硬件 I2C 主机 / 从机驱动实现
 * @note    1. 内部等待宏内置 CLRWDT()，避免总线超时遇短周期 WDT 误复位。
 *          2. 内联标志等待与扁平化 I2C_MasterReadReg，将最深堆栈压至 2 级（适配 8 级堆栈）。
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_I2C
#include "../inc/sc8f096_i2c.h"

/* 内联等待 IICIF 宏（零额外堆栈 + 喂狗防短周期 WDT 误复位） */
#define I2C_WAIT_FLAG_OR_RET()                  \
    do {                                        \
        uint16_t _cnt = I2C_WAIT_TIMEOUT;       \
        while (!IICIF)                          \
        {                                       \
            CLRWDT();                           \
            if (--_cnt == 0U) { return SC_TIMEOUT; } \
        }                                       \
        IICIF = 0;                              \
    } while (0)

/* 初始化 I2C 主机（调用前请确保 SCL/SDA 的 TRIS=1 且 ANSEL=0） */
void I2C_MasterInit(uint8_t iicadd_brg)
{
    IICIE   = 0;
    BCLIE   = 0;
    IICCON  = 0;
    IICCON2 = 0;
    IICADD  = iicadd_brg;
    IICIF   = 0;
    BCLIF   = 0;
    IICCON  = 0x20U; /* IICEN=1, IICM=00(主控模式) */
}

void I2C_DeInit(void)
{
    IICIE   = 0;
    BCLIE   = 0;
    IICCON  = 0;
    IICCON2 = 0;
    IICIF   = 0;
    BCLIF   = 0;
}

uint8_t I2C_Start(void)
{
    IICIF = 0;
    SEN   = 1;
    I2C_WAIT_FLAG_OR_RET();
    return SC_OK;
}

uint8_t I2C_Restart(void)
{
    IICIF = 0;
    RSEN  = 1;
    I2C_WAIT_FLAG_OR_RET();
    return SC_OK;
}

uint8_t I2C_Stop(void)
{
    IICIF = 0;
    PEN   = 1;
    I2C_WAIT_FLAG_OR_RET();
    return SC_OK;
}

/* 主机发送 1 字节；*out_nack=0 表示收到从机 ACK，1 表示 NACK（可传 NULL） */
uint8_t I2C_WriteByte(uint8_t dat, uint8_t *out_nack)
{
    IICWCOL = 0;
    IICIF   = 0;
    IICBUF  = dat;
    I2C_WAIT_FLAG_OR_RET();
    if (out_nack != 0)
    {
        *out_nack = ACKSTAT ? 1U : 0U;
    }
    return SC_OK;
}

/* 主机接收 1 字节；send_nack=0 回 ACK，send_nack=1 回 NACK */
uint8_t I2C_ReadByte(uint8_t send_nack, uint8_t *out_dat)
{
    if (!out_dat) { return SC_PARAM_ERR; }
    IICIF = 0;
    RCEN  = 1;
    I2C_WAIT_FLAG_OR_RET();
    *out_dat = IICBUF;
    ACKDT    = send_nack ? 1 : 0;
    ACKEN    = 1;
    I2C_WAIT_FLAG_OR_RET();
    return SC_OK;
}

/* 便捷封装：写从机单寄存器（dev_addr8 为 8 位写地址，如 0xA0；仅占 2 级堆栈） */
uint8_t I2C_MasterWriteReg(uint8_t dev_addr8, uint8_t reg_addr, uint8_t dat)
{
    uint8_t nack;
    if (I2C_Start() != SC_OK) { return SC_TIMEOUT; }
    if (I2C_WriteByte((uint8_t)(dev_addr8 & 0xFEU), &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    if (I2C_WriteByte(reg_addr, &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    if (I2C_WriteByte(dat, &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    return I2C_Stop();
}

/* 便捷封装：读从机单寄存器（扁平化实现，不再经由 ReadMulti，仅占 2 级堆栈） */
uint8_t I2C_MasterReadReg(uint8_t dev_addr8, uint8_t reg_addr, uint8_t *out_dat)
{
    uint8_t nack;
    if (!out_dat) { return SC_PARAM_ERR; }
    if (I2C_Start() != SC_OK) { return SC_TIMEOUT; }
    if (I2C_WriteByte((uint8_t)(dev_addr8 & 0xFEU), &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    if (I2C_WriteByte(reg_addr, &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    if (I2C_Restart() != SC_OK)
    {
        I2C_Stop();
        return SC_TIMEOUT;
    }
    if (I2C_WriteByte((uint8_t)(dev_addr8 | 0x01U), &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    if (I2C_ReadByte(1U, out_dat) != SC_OK)
    {
        I2C_Stop();
        return SC_TIMEOUT;
    }
    return I2C_Stop();
}

/* 便捷封装：连续读从机多字节（仅占 2 级堆栈） */
uint8_t I2C_MasterReadMulti(uint8_t dev_addr8, uint8_t reg_addr, uint8_t *buf, uint8_t len)
{
    uint8_t nack;
    uint8_t i;

    if (!buf || len == 0U) { return SC_PARAM_ERR; }
    if (I2C_Start() != SC_OK) { return SC_TIMEOUT; }
    if (I2C_WriteByte((uint8_t)(dev_addr8 & 0xFEU), &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    if (I2C_WriteByte(reg_addr, &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    if (I2C_Restart() != SC_OK)
    {
        I2C_Stop();
        return SC_TIMEOUT;
    }
    if (I2C_WriteByte((uint8_t)(dev_addr8 | 0x01U), &nack) != SC_OK || nack)
    {
        I2C_Stop();
        return SC_ERR;
    }
    for (i = 0U; i < len; i++)
    {
        if (I2C_ReadByte((i == (uint8_t)(len - 1U)) ? 1U : 0U, &buf[i]) != SC_OK)
        {
            I2C_Stop();
            return SC_TIMEOUT;
        }
    }
    return I2C_Stop();
}

/* 初始化 I2C 从机（addr8 为 7 位地址左移 1 位，例如 0xA0） */
void I2C_SlaveInit(uint8_t addr8, uint8_t timeout_sel, uint8_t en_sp_int, uint8_t en_gc)
{
    uint8_t mode;
    IICIE   = 0;
    IICCON  = 0;
    IICCON2 = 0;

    IICADD  = (uint8_t)(addr8 & 0xFEU);
    GCEN    = en_gc ? 1 : 0;
    SEN     = 1; /* 从机默认使能时钟延长，防止 CPU 来不及响应 */
    mode    = en_sp_int ? 0x02U : 0x01U;
    IICCON  = (uint8_t)(0x30U | (timeout_sel & 0x0CU) | mode); /* IICEN=1, IICCKP=1 */

    IICIF   = 0;
    PEIE    = 1;
    IICIE   = 1;
}

/* 设置从机地址屏蔽寄存器 IICMSK（按手册 17.4.4 通过 IICM=11 临时访问） */
void I2C_SlaveSetMask(uint8_t mask)
{
    uint8_t old_con;
    old_con = IICCON;
    IICCON  = (uint8_t)((old_con & 0xFCU) | 0x03U);
    IICADD  = mask;
    IICCON  = old_con;
}

#endif /* SC_USE_I2C */
