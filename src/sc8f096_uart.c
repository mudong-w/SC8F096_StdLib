/******************************************************************************
 * @file    sc8f096_uart.c
 * @brief   SC8F096 USART0 & USART1 驱动实现（带使能检查与发送超时保护）
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_UART
#include "../inc/sc8f096_uart.h"

uint8_t UART_TryCalcBRG(uint32_t baud, uint8_t *out_brg)
{
    if (!out_brg || baud < 3907UL || baud > 1000000UL) { return SC_PARAM_ERR; }
    *out_brg = UART_CALC_BRG(baud);
    return SC_OK;
}

/*======================== USART0 ========================*/
#if SC_UART0_RX_QUEUE_SIZE
static volatile uint8_t s_rx_queue[UART0_RX_QUEUE_SIZE];
static volatile uint8_t s_rx_head;
static volatile uint8_t s_rx_tail;
static volatile uint8_t s_rx_overflow;

void UART0_RxIRQHandler(void)
{
    uint8_t dat;
    uint8_t next;
    uint8_t count;
    for (count = 0U; count < 2U && RC0IF; count++)
    {
        dat = RCREG0;
        next = (uint8_t)((s_rx_head + 1U) & (UART0_RX_QUEUE_SIZE - 1U));
        if (next == s_rx_tail) { s_rx_overflow = 1U; }
        else
        {
            s_rx_queue[s_rx_head] = dat;
            s_rx_head = next;
        }
    }
    if (OERR0)
    {
        s_rx_overflow = 1U;
        CREN0 = 0;
        NOP();
        CREN0 = 1;
    }
}

uint8_t UART0_ReadBuffered(uint8_t *dat)
{
    if (!dat) { return SC_PARAM_ERR; }
    if (s_rx_head == s_rx_tail) { return SC_BUSY; }
    *dat = s_rx_queue[s_rx_tail];
    s_rx_tail = (uint8_t)((s_rx_tail + 1U) & (UART0_RX_QUEUE_SIZE - 1U));
    return SC_OK;
}

uint8_t UART0_TakeRxOverflow(void)
{
    uint8_t enabled = RC0IE;
    uint8_t lost;
    RC0IE = 0;
    lost = s_rx_overflow;
    s_rx_overflow = 0U;
    if (enabled) { RC0IE = 1; }
    return lost;
}

#endif /* SC_UART0_RX_QUEUE_SIZE */

void UART0_InitAsync(uint8_t spbrg_val, uint8_t en_rx_int)
{
    RC0IE  = 0;
    TX0IE  = 0;
    RCSTA0 = 0;
    TXSTA0 = 0;

#if SC_UART0_RX_QUEUE_SIZE
    s_rx_head = 0U;
    s_rx_tail = 0U;
    s_rx_overflow = 0U;
#endif
    SPBRG0 = spbrg_val;
    TXSTA0 = 0x20U; /* TXEN0=1, SYNC0=0(异步), 8位发送 */
    RCSTA0 = 0x90U; /* SPEN0=1, CREN0=1(连续接收), 8位接收 */

    if (en_rx_int)
    {
        PEIE  = 1;
        RC0IE = 1;
    }
}

void UART0_DeInit(void)
{
    RC0IE  = 0;
    TX0IE  = 0;
    RCSTA0 = 0;
    TXSTA0 = 0;
}

void UART0_SendByte(uint8_t dat)
{
    uint16_t timeout;

    if ((!SPEN0) || (!TXEN0)) { return; }

    timeout = UART_TX_TIMEOUT;
    while (!TRMT0)
    {
        CLRWDT();
        if (--timeout == 0U) { return; }
    }

    TXREG0 = dat;

    timeout = UART_TX_TIMEOUT;
    while (!TRMT0)
    {
        CLRWDT();
        if (--timeout == 0U) { return; }
    }
}

void UART0_SendBuf(const uint8_t *buf, uint8_t len)
{
    if (!buf) { return; }
    while (len--)
    {
        UART0_SendByte(*buf++);
    }
}

void UART0_SendString(const char *str)
{
    if (!str) { return; }
    while (*str)
    {
        UART0_SendByte((uint8_t)(*str++));
    }
}

void UART0_ClearOverrun(void)
{
    if (OERR0)
    {
        CREN0 = 0;
        NOP();
        CREN0 = 1;
    }
}

/* 非阻塞读取 1 字节（若发生溢出自动复位 CREN0 恢复接收） */
uint8_t UART0_ReadByte(uint8_t *out_dat)
{
    if (!out_dat) { return SC_PARAM_ERR; }
    if (OERR0)
    {
        CREN0 = 0;
        NOP();
        CREN0 = 1;
    }
    if (!RC0IF)
    {
        return SC_ERR;
    }
    *out_dat = RCREG0; /* 读 RCREG0 硬件自动清 RC0IF */
    return SC_OK;
}

/*======================== USART1 ========================*/
void UART1_InitAsync(uint8_t spbrg_val, uint8_t en_rx_int)
{
    RC1IE  = 0;
    TX1IE  = 0;
    RCSTA1 = 0;
    TXSTA1 = 0;

    SPBRG1 = spbrg_val;
    TXSTA1 = 0x20U; /* TXEN1=1, SYNC1=0(异步), 8位发送 */
    RCSTA1 = 0x90U; /* SPEN1=1, CREN1=1(连续接收), 8位接收 */

    if (en_rx_int)
    {
        PEIE  = 1;
        RC1IE = 1;
    }
}

void UART1_DeInit(void)
{
    RC1IE  = 0;
    TX1IE  = 0;
    RCSTA1 = 0;
    TXSTA1 = 0;
}

void UART1_SendByte(uint8_t dat)
{
    uint16_t timeout;

    if ((!SPEN1) || (!TXEN1)) { return; }

    timeout = UART_TX_TIMEOUT;
    while (!TRMT1)
    {
        CLRWDT();
        if (--timeout == 0U) { return; }
    }

    TXREG1 = dat;

    timeout = UART_TX_TIMEOUT;
    while (!TRMT1)
    {
        CLRWDT();
        if (--timeout == 0U) { return; }
    }
}

void UART1_SendBuf(const uint8_t *buf, uint8_t len)
{
    if (!buf) { return; }
    while (len--)
    {
        UART1_SendByte(*buf++);
    }
}

void UART1_SendString(const char *str)
{
    if (!str) { return; }
    while (*str)
    {
        UART1_SendByte((uint8_t)(*str++));
    }
}

void UART1_ClearOverrun(void)
{
    if (OERR1)
    {
        CREN1 = 0;
        NOP();
        CREN1 = 1;
    }
}

uint8_t UART1_ReadByte(uint8_t *out_dat)
{
    if (!out_dat) { return SC_PARAM_ERR; }
    if (OERR1)
    {
        CREN1 = 0;
        NOP();
        CREN1 = 1;
    }
    if (!RC1IF)
    {
        return SC_ERR;
    }
    *out_dat = RCREG1;
    return SC_OK;
}

#endif /* SC_USE_UART */
