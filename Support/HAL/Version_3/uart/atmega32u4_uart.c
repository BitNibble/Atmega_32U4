/*************************************************************************
    ATMEGA32U4_UART (Interrupt-Driven Overwrite RX/TX with Frame Delimiter)
Author:   Sergio Manuel Santos <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32u4 by ETT ET-BASE
Date:     21/12/2026
*************************************************************************/
/*** File Library ***/
#include "atmega32u4_uart.h"

/*** File Constant & Macro ***/
#if ( ( UART_RX_BUFFER_SIZE + UART_TX_BUFFER_SIZE ) >= ( RAMEND - 0x60 ) )
	#error "size of UART buffers larger than size of SRAM"
#endif

#define BAUD_RATE_ASYNCHRONOUS_NORMAL_MODE(baudRate, xtalCpu) (((xtalCpu) / ((baudRate) * 16UL)) - 1UL)
#define BAUD_RATE_ASYNCHRONOUS_DOUBLE_SPEED(baudRate, xtalCpu) ((((xtalCpu) / ((baudRate) * 8UL)) - 1UL) | 0x8000)

/*** File Variable ***/
static volatile UARTvar UART_Rx;
static UARTvar UART_RxBuf[UART_RX_BUFFER_SIZE + 1];
static volatile uint8_t rx_idx;
static volatile uint8_t rx_overwrite_next;

static UARTvar UART_TxBuf[UART_TX_BUFFER_SIZE + 1];
static volatile uint8_t tx_idx;
static volatile uint8_t tx_len;

/*** Procedure and Function declaration ***/
void UART_enable(uint32_t baudrate, uint8_t FDbits, uint8_t Stopbits, uint8_t Parity);
UARTvar UART_read(void);
UARTvar UART_getch(void);
UARTvar* UART_gets(void);
uint8_t UART_available(void);
void UART_rxflush(void);
void UART_write(UARTvar data);
void UART_putch(UARTvar c);
void UART_puts(const UARTvar* s);
void UART_disable(void);

void USART1_RX_ISR(void);
void USART1_UDRE_ISR(void);

/*** Internal State ***/
static UART_Handler atmega32u4_uart_setup = {
    // Parameters
    .par = {
        .baudrate    = 9600UL,
        .ubrr        = 103U,
        .FDbits      = 8U,
        .Stopbits    = 1U,
        .Parity      = NONE,
        .last_error  = 0U,
        .frame_ready = 0U
    },
    // V-table
    .enable    = UART_enable,
    .read      = UART_read,
    .getch     = UART_getch,
    .gets      = UART_gets,
    .available = UART_available,
    .rxflush   = UART_rxflush,
    .write     = UART_write,
    .putch     = UART_putch,
    .puts      = UART_puts,
    .disable   = UART_disable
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

        // Initialize RX and TX buffers
        UART_Rx = 0;
        rx_idx = 0;
        rx_overwrite_next = 0;
        UART_RxBuf[0] = '\0';

        tx_idx = 0;
        tx_len = 0;
        UART_TxBuf[0] = '\0';

        atmega32u4_uart_setup.par.last_error  = 0;
        atmega32u4_uart_setup.par.frame_ready = 0;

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

        // Register IRQ callbacks
        irq()->uart->usart1->rxc  = USART1_RX_ISR;
        irq()->uart->usart1->udre = USART1_UDRE_ISR;

        // Enable receiver, transmitter, and RX complete interrupt (UDRIE1 enabled on TX)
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
    atmega32u4_uart_setup.par.frame_ready = 0;
    return UART_RxBuf;
}

uint8_t UART_available(void)
{
    return atmega32u4_uart_setup.par.frame_ready;
}

void UART_rxflush(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        UART_Rx = 0;
        rx_idx = 0;
        rx_overwrite_next = 0;
        UART_RxBuf[0] = '\0';
        atmega32u4_uart_setup.par.frame_ready = 0;
    }
}

void UART_write(UARTvar data)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        // Overwrite TX buffer with single latest byte
        UART_TxBuf[0] = data;
        UART_TxBuf[1] = '\0';
        tx_idx = 0;
        tx_len = 1;

        // Enable Data Register Empty interrupt to transmit asynchronously
        dev()->usart1->ucsr1b.var |= (1 << UDRIE1);
    }
}

void UART_putch(UARTvar c)
{
    UART_write(c);
}

void UART_puts(const UARTvar* s)
{
    uint8_t i = 0;

    if(!s || !s[0]){
        return;
    }

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        // Overwrite TX buffer from index 0 with the newest outgoing message
        while(s[i] != '\0' && i < UART_TX_BUFFER_SIZE){
            UART_TxBuf[i] = s[i];
            i++;
        }
        UART_TxBuf[i] = '\0';
        tx_idx = 0;
        tx_len = i;

        // Trigger interrupt-driven transmission
        dev()->usart1->ucsr1b.var |= (1 << UDRIE1);
    }
}

void UART_disable(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->usart1->ucsr1b.var = 0x00;
        irq()->uart->usart1->rxc  = NULL;
        irq()->uart->usart1->udre = NULL;

        UART_Rx = 0;
        rx_idx = 0;
        rx_overwrite_next = 0;
        UART_RxBuf[0] = '\0';

        tx_idx = 0;
        tx_len = 0;
        UART_TxBuf[0] = '\0';

        atmega32u4_uart_setup.par.frame_ready = 0;
        dev()->cpu->prr1.var |= (1 << PRUSART1);
    }
}

/*** Interrupts ***/
void USART1_RX_ISR(void)
{
    uint8_t usr = dev()->usart1->ucsr1a.var;
    atmega32u4_uart_setup.par.last_error = (usr & ((1 << FE1) | (1 << DOR1) | (1 << UPE1)));

    UARTvar data = dev()->usart1->udr1.var;
    UART_Rx = data;

    // Start overwriting from index 0 when previous frame completed or buffer hit capacity
    if(rx_overwrite_next || rx_idx >= UART_RX_BUFFER_SIZE){
        rx_idx = 0;
        rx_overwrite_next = 0;
        atmega32u4_uart_setup.par.frame_ready = 0;
    }

    UART_RxBuf[rx_idx++] = data;
    UART_RxBuf[rx_idx]   = '\0';

    if(data == UART_FRAME_DELIMITER){
        rx_overwrite_next = 1;
        atmega32u4_uart_setup.par.frame_ready = 1;
    }
}

void USART1_UDRE_ISR(void)
{
    if(tx_idx < tx_len){
        dev()->usart1->udr1.var = UART_TxBuf[tx_idx++];
    } else {
        // Message complete: disable UDRE interrupt until next write/puts
        dev()->usart1->ucsr1b.var &= ~(1 << UDRIE1);
    }
}

/*** EOF ***/

