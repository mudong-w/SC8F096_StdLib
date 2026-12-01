/******************************************************************************
 * @file    sc8f096_eeprom.h
 * @note    非可重入接口：禁止在中断服务函数中调用 EEPROM/ROM 读写，以免破坏 EEADR/EEPGD。
 * @brief   SC8F096 程序 EEPROM (256x16位) 读写 & 程序 ROM (8Kx16位) 只读驱动
 * @note    1. EEPROM 写入耗时约 4.6ms，期间 CPU 暂停，芯片写前自动清 WDT。
 *          2. EEPROM 写电压要求 VDD = 2.5V ~ 5.5V。
 *          3. 读操作 RD=1 后必须紧跟两条 NOP。
 ******************************************************************************/
#ifndef __SC8F096_EEPROM_H__
#define __SC8F096_EEPROM_H__

#ifndef __SC8F096_CONF_H__
#include "sc8f096_conf.h"
#endif

uint16_t EE_ReadWord(uint8_t addr);
uint8_t  EE_WriteWord(uint8_t addr, uint16_t val);
uint8_t  EE_WriteWordVerify(uint8_t addr, uint16_t val);
uint16_t ROM_ReadWord(uint16_t rom_addr);
uint8_t  ROM_ReadLowByte(uint16_t rom_addr);

#endif /* __SC8F096_EEPROM_H__ */
