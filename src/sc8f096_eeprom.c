/******************************************************************************
 * @file    sc8f096_eeprom.c
 * @brief   SC8F096 EEPROM 与程序存储器读取驱动实现
 ******************************************************************************/
#include "../inc/sc8f096_conf.h"

#if SC_USE_EEPROM
#include "../inc/sc8f096_eeprom.h"

/* 读取程序 EEPROM (EEPGD=0，地址 0x00~0xFF，返回 16 位字) */
uint16_t EE_ReadWord(uint8_t addr)
{
    uint16_t val;
    EEADR = addr;
    EEPGD = 0;
    RD    = 1;
    NOP();
    NOP();
    val  = (uint16_t)EEDAT;
    val |= (uint16_t)((uint16_t)EEDATH << 8);
    return val;
}

/* 写入程序 EEPROM (自动保存/恢复 GIE，严格按 0x55 -> 0xAA -> WR=1 序列) */
uint8_t EE_WriteWord(uint8_t addr, uint16_t val)
{
    uint8_t gie_bak;
    uint8_t err;

    EEADR  = addr;
    EEDAT  = (uint8_t)(val & 0xFFU);
    EEDATH = (uint8_t)(val >> 8);
    EEPGD  = 0;
    WREN   = 1;

    gie_bak = GIE;
    while (GIE) { GIE = 0; }

    EECON2 = 0x55U;
    EECON2 = 0xAAU;
    WR     = 1;
    NOP();
    NOP();
    CLRWDT();

    WREN = 0;
    err  = WRERR;
    if (gie_bak) { GIE = 1; }

    return err ? SC_ERR : SC_OK;
}

/* 写入并回读校验 */
uint8_t EE_WriteWordVerify(uint8_t addr, uint16_t val)
{
    if (EE_WriteWord(addr, val) != SC_OK)
    {
        return SC_ERR;
    }
    return (EE_ReadWord(addr) == val) ? SC_OK : SC_ERR;
}

/* 读取程序 ROM (EEPGD=1，地址 0x0000~0x1FFF，返回完整 16 位指令字) */
uint16_t ROM_ReadWord(uint16_t rom_addr)
{
    uint16_t val;
    EEADR  = (uint8_t)(rom_addr & 0xFFU);
    EEADRH = (uint8_t)((rom_addr >> 8) & 0x1FU);
    EEPGD  = 1;
    RD     = 1;
    NOP();
    NOP();
    val  = (uint16_t)EEDAT;
    val |= (uint16_t)((uint16_t)EEDATH << 8);
    return val;
}

/* 读取程序 ROM 低 8 位（用于读取 const unsigned char @ addr 滚码/常量） */
uint8_t ROM_ReadLowByte(uint16_t rom_addr)
{
    EEADR  = (uint8_t)(rom_addr & 0xFFU);
    EEADRH = (uint8_t)((rom_addr >> 8) & 0x1FU);
    EEPGD  = 1;
    RD     = 1;
    NOP();
    NOP();
    return EEDAT;
}

#endif /* SC_USE_EEPROM */
