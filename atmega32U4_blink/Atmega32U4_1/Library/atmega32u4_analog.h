/************************************************************************
    ATMEGA32U4_ANALOG (Interrupt-Driven Multi-Channel Oversampled ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
************************************************************************/
#ifndef _ATMEGA32U4_ANALOG_H_
#define _ATMEGA32U4_ANALOG_H_

/*** Library ***/
#include "atmega32u4.h"

/*** Constant & Macro ***/
#if !defined(__AVR_ATmega16U4__) && !defined(__AVR_ATmega32U4__)
	#error "Not ATmega32U4"
#endif

#define ADC_MAX_CHANNEL   14  // ATmega32U4 supports up to 12 external + internal channels
#define ADC_NUMBER_SAMPLE 2   // 2^ADC_NUMBER_SAMPLE samples averaged per reading (0..4)

/*** Parameter ***/
typedef struct {
	uint8_t VREFF;
	uint8_t DIVISION_FACTOR;
} analog_parameter;

/*** Handler ***/
typedef struct {
	analog_parameter par;

	// V-table
	int (*read)(int selection);
	void (*disable)(void);
} ANALOG_Handler;

ANALOG_Handler analog_enable(uint8_t Vreff, uint8_t Divfactor, int n_channel, ...);
ANALOG_Handler* analog(void);

#endif
/*** EOF ***/

