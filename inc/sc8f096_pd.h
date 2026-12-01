/******************************************************************************
 * @file    sc8f096_pd.h
 * @brief   SC8F096 USB Type-C PD Sink 物理层收发器驱动 (CC0=RC2, CC1=RC3)
 * @note    1. 仅支持 Sink(Consumer) 端 SOP 数据包，硬件自动处理 4b5b/BMC/CRC。
 *          2. 与 RGB 彩灯驱动共用 30 字节物理缓存及 0x19B，严禁同时使用！
 *          3. 最大接收 30 字节，发送仅支持 2 字节(控制包) 或 6 字节(数据包)。
 ******************************************************************************/
#ifndef __SC8F096_PD_H__
#define __SC8F096_PD_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* CC 通道选择 */
#define PD_CC0              0U
#define PD_CC1              1U
#define PD_CC_NONE          0xFFU

/* CC 比较器负端参考电压 (CCx_CVS<1:0>) */
#define PD_CC_VREF_0V22     0x00U   /* 0.22V (检测 Source 连接/断开) */
#define PD_CC_VREF_0V55     0x04U   /* 0.55V */
#define PD_CC_VREF_0V66     0x08U   /* 0.66V (区分 500mA / 1.5A Rp) */
#define PD_CC_VREF_1V23     0x0CU   /* 1.23V (区分 1.5A / 3.0A Rp)  */

/* PD 发送 LDO 电平（SC8F096.h 中 PDCON0.6 命名为 PD_BUF，对应手册 PD_LDO） */
#define PD_TX_LDO_VDD       0U      /* 输出电平 = VDD */
#define PD_TX_LDO_1V1       1U      /* 输出电平 = 1.1V (标准 BMC 电平) */

/* 快捷宏 */
#define PD_ClearRxFlag()    do { PDRIF = 0; } while (0)
#define PD_ClearTxFlag()    do { PDSIF = 0; } while (0)
#define PD_IsReceiving()    (!REC_S)

/* API 函数声明 */
void    PD_CC_Config(uint8_t cc_ch, uint8_t en_rd_5k1, uint8_t en_cmp, uint8_t en_hys, uint8_t vref_sel);
uint8_t PD_CC_GetCmpOut(uint8_t cc_ch);
uint8_t PD_DetectAttach(void);

void    PD_InitRx(uint8_t cc_ch, uint8_t en_rx_int);
/* 在 ISR 中确认 PEIE && PDRIE && PDRIF 后调用；保留一个完整包，满时保留旧包并记录溢出。 */
void    PD_RxIRQHandler(void);
/* 主循环：SC_BUFFER_SMALL 返回所需长度，可重试；SC_OVERFLOW 时长度为 0，勿使用本次 buf；已有完整旧包保留，后续可读取。 */
uint8_t PD_ReadRxPacket(uint8_t *buf, uint8_t max_len, uint8_t *out_len);
/* 主循环发送。接收进行中或硬件有待取包返回 SC_BUSY，请先收包再重试。 */
uint8_t PD_SendPacket(uint8_t cc_ch, uint8_t ldo_1v1, const uint8_t *buf, uint8_t len_2_or_6);
void    PD_DeInit(void);

#endif /* __SC8F096_PD_H__ */
