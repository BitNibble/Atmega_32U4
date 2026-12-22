/********************************************************************
ATMEGA 32U4
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     22122026
********************************************************************/
#ifndef _ATMEGA32U4_H_
#define _ATMEGA32U4_H_

/*** Compiler ***/
#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Working Frequency (Prefer defining F_CPU in Project Compiler Symbols) ***/
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/*** Library ***/
#include <avr/io.h>
#include "atmega32u4_dev.h"
#include "atmega32u4_irq.h"
#include <avr/boot.h>
#include <avr/fuse.h>
#include <avr/wdt.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
#include <util/atomic.h>
#include <util/delay.h>

/*** Common ***/
uint16_t ReadHLByte(U_dbyte reg);
uint16_t ReadLHByte(U_dbyte reg);
U_dbyte WriteHLByte(uint16_t val);
U_dbyte WriteLHByte(uint16_t val);
uint16_t SwapByte(uint16_t num);
uint8_t ByteMask(uint8_t target, uint8_t mask);
void ByteSet(uint8_t* target, uint8_t set);
void ByteClear(uint8_t* target, uint8_t clear);
uint8_t ByteShiftright(uint8_t target, uint8_t shift);
uint8_t ByteShiftleft(uint8_t target, uint8_t shift);
/******/
void ClockPrescalerSelect(uint8_t prescaler);
void MoveInterruptsToBoot(void);
void MoveInterruptsToSram(void);

#endif
/***EOF***/

