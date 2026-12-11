/**********************************************************************
    ATMEGA32U4_EEPROM
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega32U4_eeprom.h"

/*** Procedure and Function declaration ***/
uint8_t EEPROM_busy(void);
uint8_t EEPROM_read(uint16_t addr);
void EEPROM_write(uint16_t addr, uint8_t data);
void EEPROM_update(uint16_t addr, uint8_t data);
uint16_t EEPROM_read_word(uint16_t addr);
void EEPROM_write_word(uint16_t addr, uint16_t data);
void EEPROM_read_block(uint16_t addr, void* dst, uint16_t len);
void EEPROM_write_block(uint16_t addr, const void* src, uint16_t len);
void EEPROM_interrupt(uint8_t enable);

/*** Internal State ***/
static EEPROM_Handler atmega32u4_eeprom_setup = {
    // Callback
    .callback = {
        .ready_vect = NULL
    },
    // V-table
    .busy        = EEPROM_busy,
    .read        = EEPROM_read,
    .write       = EEPROM_write,
    .update      = EEPROM_update,
    .read_word   = EEPROM_read_word,
    .write_word  = EEPROM_write_word,
    .read_block  = EEPROM_read_block,
    .write_block = EEPROM_write_block,
    .interrupt   = EEPROM_interrupt
};

EEPROM_Handler* eeprom(void){ return &atmega32u4_eeprom_setup; }

/*** Procedure and Function definition ***/
uint8_t EEPROM_busy(void)
{
    return (dev()->eeprom->eecr.var & (1 << EEPE)) ? 1 : 0;
}

uint8_t EEPROM_read(uint16_t addr)
{
    if(addr >= EEPROM_SIZE) return 0xFF;

    // Wait for completion of any previous write
    while(EEPROM_busy());

    uint8_t data;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->eeprom->eear.var  = addr;
        dev()->eeprom->eecr.var |= (1 << EERE);
        data = dev()->eeprom->eedr.var;
    }
    return data;
}

void EEPROM_write(uint16_t addr, uint8_t data)
{
    if(addr >= EEPROM_SIZE) return;

    // Wait for completion of any previous write
    while(EEPROM_busy());

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        // Set Atomic Erase + Write mode (EEPM1=0, EEPM0=0) while preserving EERIE
        dev()->eeprom->eecr.var &= ~((1 << EEPM1) | (1 << EEPM0));

        dev()->eeprom->eear.var = addr;
        dev()->eeprom->eedr.var = data;

        // Critical 4-cycle window: EEMPE followed immediately by EEPE
        dev()->eeprom->eecr.var |= (1 << EEMPE);
        dev()->eeprom->eecr.var |= (1 << EEPE);
    }
}

void EEPROM_update(uint16_t addr, uint8_t data)
{
    if(addr >= EEPROM_SIZE) return;

    // Only write if stored byte differs (saves flash/EEPROM endurance)
    if(EEPROM_read(addr) != data){
        EEPROM_write(addr, data);
    }
}

uint16_t EEPROM_read_word(uint16_t addr)
{
    uint16_t low  = EEPROM_read(addr);
    uint16_t high = EEPROM_read(addr + 1U);
    return (high << 8) | low;
}

void EEPROM_write_word(uint16_t addr, uint16_t data)
{
    EEPROM_update(addr, (uint8_t)data);
    EEPROM_update(addr + 1U, (uint8_t)(data >> 8));
}

void EEPROM_read_block(uint16_t addr, void* dst, uint16_t len)
{
    uint8_t* p = (uint8_t*)dst;
    for(uint16_t i = 0; i < len; i++){
        if((addr + i) >= EEPROM_SIZE) break;
        p[i] = EEPROM_read(addr + i);
    }
}

void EEPROM_write_block(uint16_t addr, const void* src, uint16_t len)
{
    const uint8_t* p = (const uint8_t*)src;
    for(uint16_t i = 0; i < len; i++){
        if((addr + i) >= EEPROM_SIZE) break;
        EEPROM_update(addr + i, p[i]);
    }
}

void EEPROM_interrupt(uint8_t enable)
{
    if(enable){
        dev()->eeprom->eecr.var |= (1 << EERIE);
        dev()->cpu->sreg.par.i   = 1;
    } else {
        dev()->eeprom->eecr.var &= ~(1 << EERIE);
    }
}

/*** Interrupts ***/
ISR(EE_READY_vect)
{
    if(atmega32u4_eeprom_setup.callback.ready_vect){
        atmega32u4_eeprom_setup.callback.ready_vect();
    }
}

/*** EOF ***/

