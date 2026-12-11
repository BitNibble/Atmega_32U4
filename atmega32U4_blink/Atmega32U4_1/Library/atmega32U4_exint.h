/**********************************************************************
    ATMEGA32U4_EXINT
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
#ifndef _ATMEGA32U4_EXINT_H_
#define _ATMEGA32U4_EXINT_H_

/*** Library ***/
#include "mega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega32U4__)
	#error "Not ATmega32U4"
#endif

// Sense Control Modes (ISCn[1:0])
#define EXINT_LOW_LEVEL    0
#define EXINT_ANY_CHANGE   1
#define EXINT_FALLING_EDGE 2
#define EXINT_RISING_EDGE  3

/*** Callback ***/
typedef struct {
    void (*int0_vect)(void);
    void (*int1_vect)(void);
    void (*int2_vect)(void);
    void (*int3_vect)(void);
    void (*int6_vect)(void);
    void (*pcint0_vect)(void);
} EXINT_Callback;

/*** Handler ***/
typedef struct {
    EXINT_Callback callback;

    /*** V-Table ***/
    void (*init)(void);
    void (*int0)(uint8_t sense);           // PD0
    void (*int1)(uint8_t sense);           // PD1
    void (*int2)(uint8_t sense);           // PD2
    void (*int3)(uint8_t sense);           // PD3
    void (*int6)(uint8_t sense);           // PE6
    void (*disable)(uint8_t int_num);      // 0, 1, 2, 3, or 6
    void (*pcint0)(uint8_t pin_mask);      // PB0..PB7
    void (*pcint0_disable)(uint8_t pin_mask);
} EXINT_Handler;

EXINT_Handler* exint(void);

#endif
/*** EOF ***/

