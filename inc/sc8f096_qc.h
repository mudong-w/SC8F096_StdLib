/******************************************************************************
 * @file    sc8f096_qc.h
 * @brief   SC8F096 QC 快充协议 DP(RC0) / DM(RC1) 电压输出控制驱动
 * @note    开启 DPEN/DMEN 后，硬件自动将 RC0/RC1 切换为模拟 LDO 输出态。
 ******************************************************************************/
#ifndef __SC8F096_QC_H__
#define __SC8F096_QC_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

/* 单线输出状态 */
#define QC_VOLT_HIZ         0U  /* 关闭 QC LDO，恢复普通 IO */
#define QC_VOLT_0V          1U  /* 输出 0V   */
#define QC_VOLT_0V6         2U  /* 输出 0.6V */
#define QC_VOLT_3V3         3U  /* 输出 3.3V */

/* QC2.0 标准档位快捷枚举 */
#define QC2_MODE_5V         0U  /* DP=0.6V, DM=0V   */
#define QC2_MODE_9V         1U  /* DP=3.3V, DM=0.6V */
#define QC2_MODE_12V        2U  /* DP=0.6V, DM=0.6V */
#define QC2_MODE_20V        3U  /* DP=3.3V, DM=3.3V */

void QC_SetDP(uint8_t volt_sel);
void QC_SetDM(uint8_t volt_sel);
void QC_SetQC2Voltage(uint8_t qc2_mode);
void QC_DeInit(void);

#endif /* __SC8F096_QC_H__ */
