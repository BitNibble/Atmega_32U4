/**********************************************************************
    ATMEGA32U4_AC (Analog Comparator)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
#ifndef _ATMEGA32U4_AC_H_
#define _ATMEGA32U4_AC_H_

/*** Library ***/
#include "mega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega32U4__)
	#error "Not ATmega32U4"
#endif

// Interrupt Trigger Modes (ACIS[1:0])
#define AC_TOGGLE       0
#define AC_FALLING_EDGE 2
#define AC_RISING_EDGE  3

/*** Callback ***/
typedef struct {
    void (*comp_vect)(void);
} AC_Callback;

/*** Handler ***/
typedef struct {
    AC_Callback callback;

    /*** V-Table ***/
    void (*init)(void);
    void (*enable)(void);
    void (*disable)(void);
    void (*bandgap)(uint8_t enable);           // 1 = 1.1V Bandgap on +, 0 = AIN0 (PE6) on +
    void (*neg_channel)(uint8_t ch);           // Route ADC0..ADC13 to - input (disables ADC)
    void (*capture_enable)(uint8_t enable);    // 1 = Trigger Timer 1 Input Capture on compare
    void (*digital_input)(uint8_t disable);    // 1 = Disable digital input buffer on AIN0 (DIDR1)
    void (*interrupt)(uint8_t enable, uint8_t mode);
    void (*clear_flag)(void);
    uint8_t (*output)(void);                   // Read live comparator output (ACO bit)
} AC_Handler;

AC_Handler* ac(void);

#endif
/*** EOF ***/

