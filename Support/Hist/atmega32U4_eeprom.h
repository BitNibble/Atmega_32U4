/**********************************************************************
    ATMEGA32U4_EEPROM
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
#ifndef _ATMEGA32U4_EEPROM_H_
#define _ATMEGA32U4_EEPROM_H_

/*** Library ***/
#include "mega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega32U4__)
	#error "Not ATmega32U4"
#endif

#define EEPROM_SIZE 1024U // 0x000 .. 0x3FF

// Programming Modes (EEPM[1:0])
#define EEPROM_MODE_ERASE_WRITE 0 // Atomic Erase + Write (~3.4 ms)
#define EEPROM_MODE_ERASE_ONLY  1 // Erase Only (~1.8 ms)
#define EEPROM_MODE_WRITE_ONLY  2 // Write Only (~1.8 ms)

/*** Callback ***/
typedef struct {
    void (*ready_vect)(void);
} EEPROM_Callback;

/*** Handler ***/
typedef struct {
    EEPROM_Callback callback;

    /*** V-Table ***/
    uint8_t (*busy)(void);
    uint8_t (*read)(uint16_t addr);
    void (*write)(uint16_t addr, uint8_t data);
    void (*update)(uint16_t addr, uint8_t data);
    uint16_t (*read_word)(uint16_t addr);
    void (*write_word)(uint16_t addr, uint16_t data);
    void (*read_block)(uint16_t addr, void* dst, uint16_t len);
    void (*write_block)(uint16_t addr, const void* src, uint16_t len);
    void (*interrupt)(uint8_t enable);
} EEPROM_Handler;

EEPROM_Handler* eeprom(void);

#endif
/*** EOF ***/

