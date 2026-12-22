/********************************************************************
ATMEGA 32U4 DEV
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     22122026
********************************************************************/
#ifndef _ATMEGA32U4_DEV_H_
#define _ATMEGA32U4_DEV_H_

/*** Compiler ***/
#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

/*** Library ***/
#include "atmega32u4_instance.h"

/*** Internal Function Prototypes ***/
void EnablePeripheral(uint16_t peripheral_base);
void DisablePeripheral(uint16_t peripheral_base);

/*******************************************************************/
/********************** ATMEGA 32U4 IMAGE **************************/
/*******************************************************************/
typedef const struct {
	//		Second Layer
	Atmega32U4_GPIAR* const gpiar;
	Atmega32U4_AnalogComparator* const ac;
	Atmega32U4_AnalogToDigitalConverter* const adc;
	Atmega32U4_Bootloader* const boot_load;
	Atmega32U4_CPURegister* const cpu;
	Atmega32U4_Eeprom* const eeprom;
	Atmega32U4_ExternalInterrupt* const exint;
	Atmega32U4_PORTB* const portb;
	Atmega32U4_PORTC* const portc;
	Atmega32U4_PORTD* const portd;
	Atmega32U4_PORTE* const porte;
	Atmega32U4_PORTF* const portf;
	Atmega32U4_JtagInterface* const jtag;
	Atmega32U4_PhaseLockedLoop* const pll;
	Atmega32U4_SerialPeripherialInterface* const spi;
	Atmega32U4_TimerCounter4* const tc4;
	Atmega32U4_TimerCounter1* const tc1;
	Atmega32U4_TimerCounter3* const tc3;
	Atmega32U4_TimerCounter0* const tc0;
	Atmega32U4_TwoWireSerialInterface* const twi;
	Atmega32U4_Usart1* const usart1;
	Atmega32U4_UsbDeviceRegister* const usb;
	Atmega32U4_WatchdogTimer* const wdt;
	void (*enable_peripheral)(uint16_t peripheral_base);
	void (*disable_peripheral)(uint16_t peripheral_base);
} dev_atmega32u4;

/*** Global Header ***/
dev_atmega32u4* dev(void);

#endif
/***EOF***/

