/**********************************************************************
ATMEGA32U4_USB (Lightweight CDC-ACM Virtual Serial Port)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
**********************************************************************/
#ifndef _ATMEGA32U4_USB_H_
#define _ATMEGA32U4_USB_H_

/*** Library ***/
#include "atmega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega16U4__) && !defined(__AVR_ATmega32U4__)
#error "Not ATmega32U4"
#endif

#ifndef USB_RX_BUFFER_SIZE
#define USB_RX_BUFFER_SIZE 64
#endif

#ifndef USB_VID
#define USB_VID 0x2341  // Standard ATmega32U4 CDC VID (override as needed)
#endif

#ifndef USB_PID
#define USB_PID 0x8036  // Standard ATmega32U4 CDC PID (override as needed)
#endif

/*** Parameters ***/
typedef struct {
	volatile uint8_t configured;
	volatile uint8_t dtr;
	volatile uint8_t rts;
	uint32_t baudrate;
} USB_Parameter;

/*** Handler ***/
typedef struct {
	USB_Parameter par;

	/*** V-Table ***/
	void (*enable)(void);
	uint8_t (*connected)(void);
	uint8_t (*available)(void);
	char (*read)(void);
	char* (*gets)(void);
	void (*rxflush)(void);
	void (*write)(uint8_t data);
	void (*putch)(char c);
	void (*puts)(const char* s);
	void (*write_buffer)(const uint8_t* buf, uint16_t len);
	void (*disable)(void);
} USB_Handler;

USB_Handler* usb(void);

#endif
/*** EOF ***/

