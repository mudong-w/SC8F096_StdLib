/******************************************************************************
 * @file    sc8f096_uart.h
 * @brief   SC8F096 USART0 & USART1 异步串行通信驱动
 * @note    1. 异步模式波特率发生器时钟固定为 16MHz FHSI（不受 OSCCON 影响）：
 *             SPBRG = (16000000 / (16 * Baud)) - 1 = (1000000 / Baud) - 1
 *          2. 实测修正：16MHz 下 9600bps 应为 SPBRG = 103（官方 Demo 误写 51 为 19200bps）。
 *          3. 物理引脚映射由 CONFIG 中的 USART0_PORT_SEL / USART1_PORT_SEL 选择。
 *          4. SendByte 内置使能检查与超时保护（UART_TX_TIMEOUT），防止未使能时喂狗死锁。
 ******************************************************************************/
#ifndef __SC8F096_UART_H__
#define __SC8F096_UART_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 16MHz FHSI 下异步模式常用 SPBRG 查表值 */
#define UART_BRG_4800       207U    /* 实际 4808 bps  (+0.16%) */
#define UART_BRG_9600       103U    /* 实际 9615 bps  (+0.16%) */
#define UART_BRG_14400      68U     /* 实际 14493 bps (+0.64%) */
#define UART_BRG_19200      51U     /* 实际 19231 bps (+0.16%) */
#define UART_BRG_38400      25U     /* 实际 38462 bps (+0.16%) */
#define UART_BRG_57600      16U     /* 实际 58824 bps (+2.12%) */
#define UART_BRG_115200     8U      /* 实际 111111 bps(-3.55%, 8位BRG极限) */

/* 发送等待最大循环次数（防硬件未使能时死锁） */
#define UART_TX_TIMEOUT     60000U

/* 常量表达式：对分频数四舍五入并钳位到 1..256。变量用 UART_TryCalcBRG。 */
#define UART_CALC_BRG(baud) ((uint8_t)(((baud) <= 3906UL) ? 255UL : \
    ((baud) >= 1000000UL) ? 0UL : ((1000000UL + (baud) / 2UL) / (baud) - 1UL)))
uint8_t UART_TryCalcBRG(uint32_t baud, uint8_t *out_brg);

/* USART0 中断队列使用单生产者/单消费者，预留一个空槽。 */
#define UART0_RX_QUEUE_SIZE SC_UART0_RX_QUEUE_SIZE
#if SC_UART0_RX_QUEUE_SIZE
void    UART0_RxIRQHandler(void);           /* 仅由 ISR 在 RC0IF 时调用 */
uint8_t UART0_ReadBuffered(uint8_t *dat);   /* 主循环：SC_OK / SC_BUSY / SC_PARAM_ERR */
uint8_t UART0_TakeRxOverflow(void);         /* 返回并清除硬件或队列溢出的粘滞标志 */

#endif /* SC_UART0_RX_QUEUE_SIZE */

/* 快速状态查询宏 */
#define UART0_IsRxReady()   (RC0IF)
#define UART0_IsTxDone()    (TRMT0)
#define UART1_IsRxReady()   (RC1IF)
#define UART1_IsTxDone()    (TRMT1)

/* 两路 ReadByte 的输出必填；为空返回 SC_PARAM_ERR。SendBuf/SendString 遇空指针直接返回。 */
/*---- USART0 API ----*/
/* en_rx_int=1 时开启 PEIE 和 RC0IE。无队列时模板读走并丢弃字节，可在 ISR 保存。 */
void    UART0_InitAsync(uint8_t spbrg_val, uint8_t en_rx_int);
void    UART0_DeInit(void);
void    UART0_SendByte(uint8_t dat);
void    UART0_SendBuf(const uint8_t *buf, uint8_t len);
void    UART0_SendString(const char *str);
uint8_t UART0_ReadByte(uint8_t *out_dat);
void    UART0_ClearOverrun(void);

/*---- USART1 API ----*/
void    UART1_InitAsync(uint8_t spbrg_val, uint8_t en_rx_int);
void    UART1_DeInit(void);
void    UART1_SendByte(uint8_t dat);
void    UART1_SendBuf(const uint8_t *buf, uint8_t len);
void    UART1_SendString(const char *str);
uint8_t UART1_ReadByte(uint8_t *out_dat);
void    UART1_ClearOverrun(void);

#endif /* __SC8F096_UART_H__ */
