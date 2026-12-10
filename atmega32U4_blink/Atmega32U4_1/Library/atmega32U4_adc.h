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

// Voltage Reference Options (REFS1:0)
#define ADC_REF_AREF        0  // External AREF pin
#define ADC_REF_AVCC        1  // AVCC with external capacitor on AREF
#define ADC_REF_INTERNAL2V56 3 // Internal 2.56V with external capacitor on AREF

// ATmega32U4 Single-Ended Channels (MUX5 + MUX4:0)
#define ADC_CH0             0  // PF0
#define ADC_CH1             1  // PF1
#define ADC_CH4             4  // PF4
#define ADC_CH5             5  // PF5
#define ADC_CH6             6  // PF6
#define ADC_CH7             7  // PF7
#define ADC_CH8             32 // PD4 (MUX5 = 1, MUX4:0 = 0x00)
#define ADC_CH9             33 // PD6 (MUX5 = 1, MUX4:0 = 0x01)
#define ADC_CH10            34 // PD7 (MUX5 = 1, MUX4:0 = 0x02)
#define ADC_CH11            35 // PB4 (MUX5 = 1, MUX4:0 = 0x03)
#define ADC_CH12            36 // PB5 (MUX5 = 1, MUX4:0 = 0x04)
#define ADC_CH13            37 // PB6 (MUX5 = 1, MUX4:0 = 0x05)
#define ADC_CH_TEMP         39 // Internal Temperature Sensor (MUX5 = 1, MUX4:0 = 0x07)
#define ADC_CH_1V1          30 // Internal 1.1V Bandgap
#define ADC_CH_GND          31 // 0V (GND)

// Auto-Trigger Sources (ADTS3:0)
#define ADC_TRIG_FREE_RUN   0
#define ADC_TRIG_AC         1
#define ADC_TRIG_EXT_INT0   2
#define ADC_TRIG_TC0_COMPA  3
#define ADC_TRIG_TC0_OVF    4
#define ADC_TRIG_TC1_COMPB  5
#define ADC_TRIG_TC1_OVF    6
#define ADC_TRIG_TC1_CAPT   7
#define ADC_TRIG_TC4_OVF    8
#define ADC_TRIG_TC4_COMPA  9
#define ADC_TRIG_TC4_COMPB  10
#define ADC_TRIG_TC4_COMPD  11

/*** Callback ***/
typedef struct {
    void (*adc_vect)(uint16_t result);
} ADC_Callback;

/*** Handler ***/
typedef struct {
    ADC_Callback callback;

    /*** V-Table ***/
    void (*reference)(uint8_t ref);
    void (*channel)(uint8_t ch);
    void (*prescaler)(uint8_t div);
    void (*highspeed)(uint8_t enable);
    void (*autotrigger)(uint8_t enable, uint8_t source);
    void (*interrupt)(uint8_t enable);
    void (*start)(void);
    uint8_t (*busy)(void);
    uint16_t (*read)(void);
    uint16_t (*read_channel)(uint8_t ch);
    void (*disable)(void);
} ADC_Handler;

void adc_enable(uint8_t ref, uint8_t prescaler, uint8_t interrupt);
ADC_Handler* adc(void);

#endif
/*** EOF ***/


