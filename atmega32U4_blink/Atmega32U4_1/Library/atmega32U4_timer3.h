/**********************************************************************
ATMEGA32U4_TIMER3
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     27/10/2025
**********************************************************************/
#ifndef _ATMEGA32U4_TIMER3_H_
#define _ATMEGA32U4_TIMER3_H_

/*** Library ***/
#include "atmega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega32U4__)
#error "Not ATmega32U4"
#endif

/*** Handler ***/
typedef struct {
	/*** V-Table ***/
	void (*wavegenmode)(uint8_t wavegenmode);
	void (*clear_wavegenmode)(void);
	void (*interrupt)(uint8_t interrupt);
	void (*clear_interrupt)(void);
	void (*compoutmodeA)(uint8_t mode);
	void (*compoutmodeB)(uint8_t mode);
	void (*compoutmodeC)(uint8_t mode);
	void (*clear_compoutmode)(void);
	void (*compareA)(uint16_t value);
	void (*compareB)(uint16_t value);
	void (*compareC)(uint16_t value);
	void (*icr)(uint16_t value);
	uint8_t (*start)(uint16_t prescaler);
	uint8_t (*stop)(void);
} TC3_Handler;

void tc3_enable(uint8_t wavegenmode, uint8_t interrupt);
TC3_Handler* tc3(void);

#endif
/*** EOF ***/

