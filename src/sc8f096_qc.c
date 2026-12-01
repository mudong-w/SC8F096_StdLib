/******************************************************************************
 * @file    sc8f096_qc.c
 * @brief   SC8F096 QC 快充模块驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_QC
#include "../inc/sc8f096_qc.h"

void QC_SetDP(uint8_t volt_sel)
{
    switch (volt_sel)
    {
        case QC_VOLT_0V:
            DPDAT = 0; DPSEL = 0; DPEN = 1;
            break;
        case QC_VOLT_0V6:
            DPSEL = 0; DPDAT = 1; DPEN = 1;
            break;
        case QC_VOLT_3V3:
            DPSEL = 1; DPDAT = 1; DPEN = 1;
            break;
        default:
            DPEN = 0; DPDAT = 0; DPSEL = 0;
            break;
    }
}

void QC_SetDM(uint8_t volt_sel)
{
    switch (volt_sel)
    {
        case QC_VOLT_0V:
            DMDAT = 0; DMSEL = 0; DMEN = 1;
            break;
        case QC_VOLT_0V6:
            DMSEL = 0; DMDAT = 1; DMEN = 1;
            break;
        case QC_VOLT_3V3:
            DMSEL = 1; DMDAT = 1; DMEN = 1;
            break;
        default:
            DMEN = 0; DMDAT = 0; DMSEL = 0;
            break;
    }
}

/* 按 QC2.0 协议设置 DP/DM 电平组合（需先完成 BC1.2 握手后再切换） */
void QC_SetQC2Voltage(uint8_t qc2_mode)
{
    switch (qc2_mode)
    {
        case QC2_MODE_9V:
            QC_SetDP(QC_VOLT_3V3);
            QC_SetDM(QC_VOLT_0V6);
            break;
        case QC2_MODE_12V:
            QC_SetDP(QC_VOLT_0V6);
            QC_SetDM(QC_VOLT_0V6);
            break;
        case QC2_MODE_20V:
            QC_SetDP(QC_VOLT_3V3);
            QC_SetDM(QC_VOLT_3V3);
            break;
        default: /* 5V */
            QC_SetDP(QC_VOLT_0V6);
            QC_SetDM(QC_VOLT_0V);
            break;
    }
}

void QC_DeInit(void)
{
    QCCON = 0;
}

#endif /* SC_USE_QC */
