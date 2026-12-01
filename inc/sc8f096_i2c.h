/******************************************************************************
 * @file    sc8f096_i2c.h
 * @brief   SC8F096 硬件 I2C 主机 / 从机驱动（带超时保护防总线死锁）
 * @note    1. 引脚位置(RB0/RB1, RA1/RA0, RC1/RC0)由 CONFIG.IIC_PORT_SEL 决定。
 *          2. 使能前必须将 SCL/SDA 对应 TRIS 置 1（输入态），硬件自动设为开漏，
 *             外部须接上拉电阻。
 *          3. 主机速率公式：FIIC = FCPU / (IICADD + 4)。
 *             例如 16MHz/4T(FCPU=4MHz) 下，IICADD=36 -> 100kHz，IICADD=6 -> 400kHz。
 ******************************************************************************/
#ifndef __SC8F096_I2C_H__
#define __SC8F096_I2C_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 从机超时保护配置（IICCON.IICTOS<1:0>） */
#define I2C_SLAVE_TO_OFF    0x00U   /* 关闭超时 */
#define I2C_SLAVE_TO_16MS   0x04U   /* 16ms 超时复位模块 */
#define I2C_SLAVE_TO_32MS   0x08U   /* 32ms 超时复位模块 */
#define I2C_SLAVE_TO_64MS   0x0CU   /* 64ms 超时复位模块 */

/* 主机单步等待超时计数（防从机掉线卡死） */
#define I2C_WAIT_TIMEOUT    2000U

/* 快捷宏 */
#define I2C_ClearFlag()         do { IICIF = 0; } while (0)
#define I2C_SlaveReleaseClk()   do { IICCKP = 1; } while (0)

/*---- 主机模式 API ----*/
void    I2C_MasterInit(uint8_t iicadd_brg);
void    I2C_DeInit(void);
uint8_t I2C_Start(void);
uint8_t I2C_Restart(void);
uint8_t I2C_Stop(void);
/* out_nack 可为空。读接口的目标指针必填，空指针返回 SC_PARAM_ERR，不启动总线操作。 */
uint8_t I2C_WriteByte(uint8_t dat, uint8_t *out_nack);
uint8_t I2C_ReadByte(uint8_t send_nack, uint8_t *out_dat);
uint8_t I2C_MasterWriteReg(uint8_t dev_addr8, uint8_t reg_addr, uint8_t dat);
uint8_t I2C_MasterReadReg(uint8_t dev_addr8, uint8_t reg_addr, uint8_t *out_dat);
uint8_t I2C_MasterReadMulti(uint8_t dev_addr8, uint8_t reg_addr, uint8_t *buf, uint8_t len);

/*---- 从机模式 API ----*/
/* 模板处理地址/读写、清溢出并释放 SCL。默认回送最后写入字节，上电初值 0xFF。 */
void    I2C_SlaveInit(uint8_t addr8, uint8_t timeout_sel, uint8_t en_sp_int, uint8_t en_gc);
void    I2C_SlaveSetMask(uint8_t mask);

#endif /* __SC8F096_I2C_H__ */
