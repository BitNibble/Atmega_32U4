/************************************************************************
    ATMEGA32U4_UART (Interrupt-Driven Overwrite RX/TX with Frame Delimiter)
Author:   Sergio Manuel Santos <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32u4 ETT ET-BASE
Date:     21/12/2026
************************************************************************/
#ifndef _ATMEGA32U4_UART_H_
#define _ATMEGA32U4_UART_H_

/*** Global Library ***/
#include "atmega32u4.h"

/*** Global Constant & Macro ***/
#if !defined(__AVR_ATmega16U4__) && !defined(__AVR_ATmega32U4__)
	#error "Not ATmega32U4"
#endif

#ifndef UART_RX_BUFFER_SIZE
	#define UART_RX_BUFFER_SIZE 64
#endif

#ifndef UART_TX_BUFFER_SIZE
	#define UART_TX_BUFFER_SIZE 64
#endif

#ifndef UART_FRAME_DELIMITER
	#define UART_FRAME_DELIMITER '\n'
#endif

#define UARTvar char

// Parity choices
#define NONE 0
#define ODD  1
#define EVEN 2

/*** Parameters ***/
typedef struct {
    uint32_t baudrate;
    uint16_t ubrr;
    uint8_t FDbits;
    uint8_t Stopbits;
    uint8_t Parity;
    uint8_t last_error;
    volatile uint8_t frame_ready;
} UART_Parameter;

/*** Handler ***/
typedef struct {
    UART_Parameter par;

    /*** V-Table ***/
    void (*enable)(uint32_t baudrate, uint8_t FDbits, uint8_t Stopbits, uint8_t Parity);
    UARTvar (*read)(void);
    UARTvar (*getch)(void);
    UARTvar* (*gets)(void);
    uint8_t (*available)(void);
    void (*rxflush)(void);
    void (*write)(UARTvar data);
    void (*putch)(UARTvar c);
    void (*puts)(const UARTvar* s);
    void (*disable)(void);
} UART_Handler;

UART_Handler* uart(void);

#endif
/*** EOF ***/

