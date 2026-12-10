/************************************************************************
Atmega32u4Uart
Author: Sergio Manuel Santos
<sergio.salazar.santos@gmail.com>
License: GNU General Public License
Hardware: Atmega32u4 ETT ET-BASE
Date: 03122023
Comment:
stable
************************************************************************/
#ifndef _ATMEGA32U4_UART_H_
#define _ATMEGA32U4_UART_H_

/*** Global Library ***/
#include "mega32u4.h"

/*** Global Constant & Macro ***/
#ifndef GLOBAL_INTERRUPT_ENABLE
#define GLOBAL_INTERRUPT_ENABLE 7
#endif
#ifndef UART_RX_BUFFER_SIZE
#define UART_RX_BUFFER_SIZE 32
#endif
#define UARTvar char
// Parity choices
#define NONE 0
#define EVEN 2
#define ODD  1

/*** Global Variable ***/
typedef struct {
	uint32_t baudrate;
	uint16_t ubrr;
	uint8_t FDbits;
	uint8_t Stopbits;
	uint8_t Parity;
} uartparameter;

struct uart {
	// Parameters
	uartparameter par;
	// prototype pointers
	UARTvar (*read)(void);
	UARTvar (*getch)(void);
	UARTvar* (*gets)(void);
	void (*rxflush)(void);
	void (*write)(UARTvar data);
	void (*putch)(UARTvar c);
	void (*puts)(UARTvar* s);
};
typedef struct uart UART;

/*** Global Header ****/
UART UARTenable(uint32_t baudrate, uint8_t FDbits, uint8_t Stopbits, uint8_t Parity);

#endif

/***EOF***/

