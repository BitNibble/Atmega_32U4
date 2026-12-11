/*************************************************************************
    ATMEGA32U4_UART
Author:   Sergio Manuel Santos <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32u4 by ETT ET-BASE
Date:     10/12/2026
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

/*** File Variable ***/
static BUFF rxbuff;
static volatile UARTvar UART_Rx;
static UARTvar UART_RxBuf[UART_RX_BUFFER_SIZE + 1];

/*** Procedure and Function declaration ***/
void UART_enable(uint32_t baudrate, uint8_t FDbits, uint8_t Stopbits, uint8_t Parity);
UARTvar UART_read(void);
UARTvar UART_getch(void);
UARTvar* UART_gets(void);
void UART_rxflush(void);
void UART_write(UARTvar data);
void UART_putch(UARTvar c);
void UART_puts(const UARTvar* s);
void UART_disable(void);

/*** Internal State ***/
static UART_Handler atmega32u4_uart_setup = {
    // Callback
    .callback = {
        .rx_vect = NULL,
        .tx_vect = NULL
    },
    // Parameters
    .par = {
        .baudrate   = 9600UL,
        .ubrr       = 103U,
        .FDbits     = 8U,
        .Stopbits   = 1U,
        .Parity     = NONE,
        .last_error = 0U
    },
    // V-table
    .enable  = UART_enable,
    .read    = UART_read,
    .getch   = UART_getch,
    .gets    = UART_gets,
    .rxflush = UART_rxflush,
    .write   = UART_write,
    .putch   = UART_putch,
    .puts    = UART_puts,
    .disable = UART_disable
};

UART_Handler* uart(void){ return &atmega32u4_uart_setup; }

/*** Procedure and Function definition ***/
void UART_enable(uint32_t baudrate, uint8_t FDbits, uint8_t Stopbits, uint8_t Parity)
{
    uint16_t ubrr_val;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        // Power up USART1 (PRUSART1 = bit 0 of PRR1)
        dev()->cpu->prr1.var &= ~(1 << PRUSART1);

        // Disable USART1 while reconfiguring
        dev()->usart1->ucsr1b.var = 0x00;

        // Configure TXD1 (PD3) as output, RXD1 (PD2) as input with pull-up
        dev()->portd->ddr.var  |= (1 << 3);
        dev()->portd->ddr.var  &= ~(1 << 2);
        dev()->portd->port.var |= (1 << 2);

        // Initialize RX ring buffer before enabling RX interrupt
        UART_Rx = 0;
        atmega32u4_uart_setup.par.last_error = 0;
        rxbuff = BUFFenable(UART_RX_BUFFER_SIZE, UART_RxBuf);

        // Calculate UBRR value (use 2x speed for high baud rates >= 57600)
        if(baudrate >= 57600UL){
            ubrr_val = (uint16_t)BAUD_RATE_ASYNCHRONOUS_DOUBLE_SPEED(baudrate, F_CPU);
        } else {
            ubrr_val = (uint16_t)BAUD_RATE_ASYNCHRONOUS_NORMAL_MODE(baudrate, F_CPU);
        }

        atmega32u4_uart_setup.par.baudrate = baudrate;
        atmega32u4_uart_setup.par.ubrr     = ubrr_val;

        // Set baud rate
        if(ubrr_val & 0x8000){
            dev()->usart1->ucsr1a.var = (1 << U2X1);
            ubrr_val &= ~0x8000;
        } else {
            dev()->usart1->ucsr1a.var = 0x00;
        }
        dev()->usart1->ubrr1.var = ubrr_val;

        // Set frame format: Data bits
        switch(FDbits){
            case 9:
                dev()->usart1->ucsr1b.var |= (1 << UCSZ12);
                dev()->usart1->ucsr1c.var  = (3 << UCSZ10);
                atmega32u4_uart_setup.par.FDbits = 9;
                break;
            case 7:
                dev()->usart1->ucsr1c.var  = (1 << UCSZ11);
                atmega32u4_uart_setup.par.FDbits = 7;
                break;
            case 6:
                dev()->usart1->ucsr1c.var  = (1 << UCSZ10);
                atmega32u4_uart_setup.par.FDbits = 6;
                break;
            case 5:
                dev()->usart1->ucsr1c.var  = 0x00;
                atmega32u4_uart_setup.par.FDbits = 5;
                break;
            case 8:
            default:
                dev()->usart1->ucsr1c.var  = (3 << UCSZ10);
                atmega32u4_uart_setup.par.FDbits = 8;
                break;
        }

        // Set frame format: Stop bits
        if(Stopbits == 2){
            dev()->usart1->ucsr1c.var |= (1 << USBS1);
            atmega32u4_uart_setup.par.Stopbits = 2;
        } else {
            dev()->usart1->ucsr1c.var &= ~(1 << USBS1);
            atmega32u4_uart_setup.par.Stopbits = 1;
        }

        // Set frame format: Parity (0 = NONE, 1 = ODD, 2 = EVEN)
        switch(Parity){
            case ODD:
                dev()->usart1->ucsr1c.var |= (3 << UPM10);
                atmega32u4_uart_setup.par.Parity = ODD;
                break;
            case EVEN:
                dev()->usart1->ucsr1c.var |= (1 << UPM11);
                atmega32u4_uart_setup.par.Parity = EVEN;
                break;
            case NONE:
            default:
                atmega32u4_uart_setup.par.Parity = NONE;
                break;
        }

        // Enable USART1 receiver, transmitter, and RX complete interrupt
        dev()->usart1->ucsr1b.var |= (1 << RXCIE1) | (1 << RXEN1) | (1 << TXEN1);
    }

    dev()->cpu->sreg.par.i = 1;
}

UARTvar UART_read(void)
{
    UARTvar c;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        c = UART_Rx;
        UART_Rx = 0;
    }
    return c;
}

UARTvar UART_getch(void)
{
    return UART_read();
}

UARTvar* UART_gets(void)
{
    return rxbuff.raw(&rxbuff.par);
}

void UART_rxflush(void)
{
    rxbuff.flush(&rxbuff.par);
}

void UART_write(UARTvar data)
{
    while(!(dev()->usart1->ucsr1a.var & (1 << UDRE1)));
    dev()->usart1->udr1.var = data;
}

void UART_putch(UARTvar c)
{
    UART_write(c);
}

void UART_puts(const UARTvar* s)
{
    while(*s){
        UART_putch(*(s++));
    }
}

void UART_disable(void)
{
    dev()->usart1->ucsr1b.var = 0x00;
    dev()->cpu->prr1.var |= (1 << PRUSART1);
}

/*** Interrupts ***/
ISR(USART1_RX_vect)
{
    uint8_t usr = dev()->usart1->ucsr1a.var;
    atmega32u4_uart_setup.par.last_error = (usr & ((1 << FE1) | (1 << DOR1)));

    UART_Rx = dev()->usart1->udr1.var;
    rxbuff.push(&rxbuff.par, UART_Rx);

    if(atmega32u4_uart_setup.callback.rx_vect){
        atmega32u4_uart_setup.callback.rx_vect(UART_Rx);
    }
}

ISR(USART1_TX_vect)
{
    if(atmega32u4_uart_setup.callback.tx_vect){
        atmega32u4_uart_setup.callback.tx_vect();
    }
}

/*** EOF ***/

