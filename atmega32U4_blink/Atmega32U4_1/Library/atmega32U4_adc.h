/**********************************************************************
ATMEGA32U4_ADC
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
#ifndef _ATMEGA32U4_ADC_H_
#define _ATMEGA32U4_ADC_H_

/*** Library ***/
#include "mega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega32U4__)
#error "Not ATmega32U4"
#endif

/*** Callback ***/
typedef struct {
	void (*conv_vect)(void);
} ADC_Callback;

/*** Handler ***/
typedef struct {
	ADC_Callback callback;

	/*** V-Table ***/
	void (*init)(uint8_t ref, uint8_t div);
	void (*reference)(uint8_t ref);
	void (*channel)(uint8_t ch);
	void (*prescaler)(uint8_t div);
	void (*left_adjust)(uint8_t enable);
	void (*highspeed)(uint8_t enable);
	void (*autotrigger)(uint8_t enable, uint8_t source);
	void (*digital_input)(uint16_t mask);
	void (*interrupt)(uint8_t enable);
	void (*start)(void);
	uint8_t (*busy)(void);
	uint16_t (*read)(void);
	uint16_t (*read_channel)(uint8_t ch);
	void (*enable)(void);
	void (*disable)(void);
} ADC_Handler;

ADC_Handler* adc(void);

#endif
/*** EOF ***/

