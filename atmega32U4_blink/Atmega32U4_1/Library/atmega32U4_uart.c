/*************************************************************************
Atmega32u4Uart
Author:	Sergio Manuel Santos
<sergio.salazar.santos@gmail.com>
License: GNU General Public License
Hardware: Atmega32u4 by ETT ET-BASE
Date: 03122023
Comment:
stable
*************************************************************************/
/*** File Library ***/
#include "atmega32U4_uart.h"
#include "buffer.h"

/*** File Constant & Macro ***/
#if ( ( UART_RX_BUFFER_SIZE ) >= ( RAMEND - 0x60 ) )
#error "size of UART_RX_BUFFER_SIZE larger than size of SRAM"
#endif
#define BAUD_RATE_ASYNCHRONOUS_NORMAL_MODE(baudRate, xtalCpu) (((xtalCpu) / ((baudRate) * 16UL)) - 1UL)
#define BAUD_RATE_ASYNCHRONOUS_DOUBLE_SPEED(baudRate, xtalCpu) ((((xtalCpu) / ((baudRate) * 8UL)) - 1UL) | 0x8000)
#define BAUD_RATE_SYNCHRONOUS_MASTER_MODE(baudRate, xtalCpu) (((xtalCpu) / ((baudRate) * 2UL)) - 1UL)

#define UART_FRAME_ERROR      0x0800	/* Framing Error by UART       */
#define UART_OVERRUN_ERROR    0x0400	/* Overrun condition by UART   */
#define UART_BUFFER_OVERFLOW  0x0200	/* receive ring buffer overflow */
#define UART_NO_DATA          0x0100	/* no receive data available   */

#if defined(__AVR_ATmega16U4__) || defined(__AVR_ATmega32U4__)
#define UART_RX_COMPLETE  USART1_RX_vect
#define UART_UDR_EMPTY    USART1_UDRE_vect
#define UART_TX_COMPLETE  USART1_TX_vect
#else
#error "Not Atmega 32u4"
#endif

/*** File Variable ***/
BUFF rxbuff;
volatile UARTvar UART_Rx;
UARTvar UART_RxBuf[UART_RX_BUFFER_SIZE + 1];
volatile uint8_t UART_LastRxError;

/*** File Header ***/
UARTvar uart_read(void);
UARTvar uart_getch(void);
UARTvar* uart_gets(void);
void uart_rxflush(void);
void uart_write(UARTvar data);
void uart_putch(UARTvar c);
void uart_puts(UARTvar* s);

/*** Procedure & Function ***/
UART UARTenable(uint32_t baudrate, uint8_t FDbits, uint8_t Stopbits, uint8_t Parity)
{
	UART uart;
	uint16_t ubrr_val;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		// Power up USART1 (PRUSART1 = bit 0 of PRR1)
		dev()->cpu->prr1.var &= ~(1 << PRUSART1);

		// Configure TXD1 (PD3) as output, RXD1 (PD2) as input with pull-up
		dev()->portd->ddr.var  |= (1 << 3);
		dev()->portd->ddr.var  &= ~(1 << 2);
		dev()->portd->port.var |= (1 << 2);

		rxbuff = BUFFenable(UART_RX_BUFFER_SIZE, UART_RxBuf);

		// Calculate UBRR value (use 2x speed if normal mode error > 2%, e.g., 115200 @ 16MHz)
		if(baudrate >= 57600UL){
			ubrr_val = (uint16_t)BAUD_RATE_ASYNCHRONOUS_DOUBLE_SPEED(baudrate, F_CPU);
			} else {
			ubrr_val = (uint16_t)BAUD_RATE_ASYNCHRONOUS_NORMAL_MODE(baudrate, F_CPU);
		}

		uart.par.baudrate = baudrate;
		uart.par.ubrr     = ubrr_val;

		// Vtable
		uart.read    = uart_read;
		uart.getch   = uart_getch;
		uart.gets    = uart_gets;
		uart.rxflush = uart_rxflush;
		uart.write   = uart_write;
		uart.putch   = uart_putch;
		uart.puts    = uart_puts;

		// Set baud rate
		if(ubrr_val & 0x8000){
			dev()->usart1->ucsr1a.var = (1 << U2X1);
			ubrr_val &= ~0x8000;
			} else {
			dev()->usart1->ucsr1a.var = 0x00;
		}
		dev()->usart1->ubrr1.var = ubrr_val;

		// Enable USART1 receiver, transmitter, and RX complete interrupt
		dev()->usart1->ucsr1b.var = (1 << RXCIE1) | (1 << RXEN1) | (1 << TXEN1);

		// Set frame format: Data bits
		switch(FDbits){
			case 9:
			dev()->usart1->ucsr1b.var |= (1 << UCSZ12);
			dev()->usart1->ucsr1c.var |= (3 << UCSZ10);
			uart.par.FDbits = 9;
			break;
			case 8:
			dev()->usart1->ucsr1b.var &= ~(1 << UCSZ12);
			dev()->usart1->ucsr1c.var |= (3 << UCSZ10);
			uart.par.FDbits = 8;
			break;
			case 7:
			dev()->usart1->ucsr1b.var &= ~(1 << UCSZ12);
			dev()->usart1->ucsr1c.var |= (1 << UCSZ11);
			dev()->usart1->ucsr1c.var &= ~(1 << UCSZ10);
			uart.par.FDbits = 7;
			break;
			case 6:
			dev()->usart1->ucsr1b.var &= ~(1 << UCSZ12);
			dev()->usart1->ucsr1c.var &= ~(1 << UCSZ11);
			dev()->usart1->ucsr1c.var |= (1 << UCSZ10);
			uart.par.FDbits = 6;
			break;
			case 5:
			dev()->usart1->ucsr1b.var &= ~(1 << UCSZ12);
			dev()->usart1->ucsr1c.var &= ~(3 << UCSZ10);
			uart.par.FDbits = 5;
			break;
			default:
			dev()->usart1->ucsr1b.var &= ~(1 << UCSZ12);
			dev()->usart1->ucsr1c.var |= (3 << UCSZ10);
			uart.par.FDbits = 8;
			break;
		}

		// Set frame format: Stop bits
		switch(Stopbits){
			case 1:
			dev()->usart1->ucsr1c.var &= ~(1 << USBS1);
			uart.par.Stopbits = 1;
			break;
			case 2:
			dev()->usart1->ucsr1c.var |= (1 << USBS1);
			uart.par.Stopbits = 2;
			break;
			default:
			dev()->usart1->ucsr1c.var &= ~(1 << USBS1);
			uart.par.Stopbits = 1;
			break;
		}

		// Set frame format: Parity (0 = NONE, 1 = ODD, 2 = EVEN)
		switch(Parity){
			case 0:
			dev()->usart1->ucsr1c.var &= ~(3 << UPM10);
			uart.par.Parity = 0;
			break;
			case 1:
			dev()->usart1->ucsr1c.var |= (3 << UPM10);
			uart.par.Parity = 1;
			break;
			case 2:
			dev()->usart1->ucsr1c.var |= (1 << UPM11);
			dev()->usart1->ucsr1c.var &= ~(1 << UPM10);
			uart.par.Parity = 2;
			break;
			default:
			dev()->usart1->ucsr1c.var &= ~(3 << UPM10);
			uart.par.Parity = 0;
			break;
		}
	}
	dev()->cpu->sreg.var |= (1 << GLOBAL_INTERRUPT_ENABLE);

	return uart;
}

UARTvar uart_read(void)
{
	UARTvar c;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		c = UART_Rx;
		UART_Rx = 0;
	}
	return c;
}

UARTvar uart_getch(void)
{
	return uart_read();
}

UARTvar* uart_gets(void)
{
	return rxbuff.raw(&rxbuff.par);
}

void uart_rxflush(void)
{
	rxbuff.flush(&rxbuff.par);
}

void uart_write(UARTvar data)
{
	// Wait until transmit buffer is ready (UDRE1 == 1)
	while(!(dev()->usart1->ucsr1a.var & (1 << UDRE1)));
	dev()->usart1->udr1.var = data;
}

void uart_putch(UARTvar c)
{
	uart_write(c);
}

void uart_puts(UARTvar* s)
{
	while(*s){
		uart_putch(*(s++));
	}
}

/*** File Interrupt ***/
ISR(UART_RX_COMPLETE)
{
	uint8_t usr = dev()->usart1->ucsr1a.var;
	UART_LastRxError = (usr & ((1 << FE1) | (1 << DOR1)));

	UART_Rx = dev()->usart1->udr1.var;
	rxbuff.push(&rxbuff.par, UART_Rx);
}

/***EOF***/

