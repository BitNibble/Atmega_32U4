/**********************************************************************
    ATMEGA32U4_SPI
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega32u4_spi.h"

/*** Define & Macro ***/
#define SPI_TIMEOUT_TICKS 10000U

/*** Procedure and Function declaration ***/
void SPI_enable(uint8_t role, uint8_t mode, uint8_t prescaler, uint8_t interrupt);
void SPI_mode(uint8_t mode);
void SPI_data_order(uint8_t order);
void SPI_prescaler(uint8_t div);
void SPI_interrupt(uint8_t enable);
void SPI_ss_low(void);
void SPI_ss_high(void);
uint8_t SPI_transfer(uint8_t data);
void SPI_write(uint8_t data);
uint8_t SPI_read(void);
void SPI_transfer_buffer(const uint8_t* tx_buf, uint8_t* rx_buf, uint16_t len);
void SPI_disable(void);

/*** Internal State ***/
static SPI_Handler atmega32u4_spi_setup = {
    // V-table
    .enable          = SPI_enable,
    .mode            = SPI_mode,
    .data_order      = SPI_data_order,
    .prescaler       = SPI_prescaler,
    .interrupt       = SPI_interrupt,
    .ss_low          = SPI_ss_low,
    .ss_high         = SPI_ss_high,
    .transfer        = SPI_transfer,
    .write           = SPI_write,
    .read            = SPI_read,
    .transfer_buffer = SPI_transfer_buffer,
    .disable         = SPI_disable
};

SPI_Handler* spi(void){ return &atmega32u4_spi_setup; }

/*** Procedure and Function definition ***/
void SPI_enable(uint8_t role, uint8_t mode, uint8_t prescaler, uint8_t interrupt)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        // Power up SPI (PRSPI = bit 2 of PRR0)
        dev()->cpu->prr0.var &= ~(1 << PRSPI);

        // Clear SPCR & SPSR before configuring
        dev()->spi->spcr.var = 0x00;
        dev()->spi->spsr.var = 0x00;

        if(role == SPI_MASTER){
            // PB0 (SS), PB1 (SCK), PB2 (MOSI) as outputs; PB3 (MISO) as input
            dev()->portb->ddr.var  |= ((1 << SPI_SS_PIN) | (1 << SPI_SCK_PIN) | (1 << SPI_MOSI_PIN));
            dev()->portb->ddr.var  &= ~(1 << SPI_MISO_PIN);
            dev()->portb->port.var |= (1 << SPI_SS_PIN); // Deselect SS (active low)

            dev()->spi->spcr.var |= (1 << MSTR);
        } else {
            // Slave mode: PB0 (SS), PB1 (SCK), PB2 (MOSI) as inputs; PB3 (MISO) as output
            dev()->portb->ddr.var  &= ~((1 << SPI_SS_PIN) | (1 << SPI_SCK_PIN) | (1 << SPI_MOSI_PIN));
            dev()->portb->ddr.var  |= (1 << SPI_MISO_PIN);
            dev()->portb->port.var |= (1 << SPI_SS_PIN); // Pull-up on SS to avoid floating select

            dev()->spi->spcr.var &= ~(1 << MSTR);
        }

        SPI_mode(mode);
        SPI_data_order(SPI_MSB_FIRST);
        SPI_prescaler(prescaler);

        // Enable SPI peripheral (SPE)
        dev()->spi->spcr.var |= (1 << SPE);

        // Clear any stale SPIF flag by reading SPSR then SPDR
        (void)dev()->spi->spsr.var;
        (void)dev()->spi->spdr.var;

        SPI_interrupt(interrupt);
    }
}

void SPI_mode(uint8_t mode)
{
    dev()->spi->spcr.var &= ~((1 << CPOL) | (1 << CPHA));
    switch(mode){
        case SPI_MODE0:
            break;
        case SPI_MODE1:
            dev()->spi->spcr.var |= (1 << CPHA);
            break;
        case SPI_MODE2:
            dev()->spi->spcr.var |= (1 << CPOL);
            break;
        case SPI_MODE3:
            dev()->spi->spcr.var |= ((1 << CPOL) | (1 << CPHA));
            break;
        default:
            break;
    }
}

void SPI_data_order(uint8_t order)
{
    if(order == SPI_LSB_FIRST){
        dev()->spi->spcr.var |= (1 << DORD);
    } else {
        dev()->spi->spcr.var &= ~(1 << DORD);
    }
}

void SPI_prescaler(uint8_t div)
{
    dev()->spi->spcr.var &= ~((1 << SPR1) | (1 << SPR0));
    dev()->spi->spsr.var &= ~(1 << SPI2X);

    switch(div){
        case 2:
            dev()->spi->spsr.var |= (1 << SPI2X);
            break;
        case 4:
            break;
        case 8:
            dev()->spi->spsr.var |= (1 << SPI2X);
            dev()->spi->spcr.var |= (1 << SPR0);
            break;
        case 16:
            dev()->spi->spcr.var |= (1 << SPR0);
            break;
        case 32:
            dev()->spi->spsr.var |= (1 << SPI2X);
            dev()->spi->spcr.var |= (1 << SPR1);
            break;
        case 64:
            dev()->spi->spcr.var |= (1 << SPR1);
            break;
        case 128:
            dev()->spi->spcr.var |= ((1 << SPR1) | (1 << SPR0));
            break;
        default:
            dev()->spi->spcr.var |= (1 << SPR0); // Default fosc/16 (1 MHz @ 16 MHz)
            break;
    }
}

void SPI_interrupt(uint8_t enable)
{
    if(enable){
        dev()->spi->spcr.var |= (1 << SPIE);
        dev()->cpu->sreg.var |= (1 << 7);
    } else {
        dev()->spi->spcr.var &= ~(1 << SPIE);
        irq()->spi->stc = NULL;
    }
}

void SPI_ss_low(void)
{
    dev()->portb->port.var &= ~(1 << SPI_SS_PIN);
}

void SPI_ss_high(void)
{
    dev()->portb->port.var |= (1 << SPI_SS_PIN);
}

uint8_t SPI_transfer(uint8_t data)
{
    uint16_t timeout = 0;

    dev()->spi->spdr.var = data;
    while(!(dev()->spi->spsr.var & (1 << SPIF))){
        if(++timeout > SPI_TIMEOUT_TICKS){
            break;
        }
    }
    return dev()->spi->spdr.var;
}

void SPI_write(uint8_t data)
{
    (void)SPI_transfer(data);
}

uint8_t SPI_read(void)
{
    return SPI_transfer(0xFF);
}

void SPI_transfer_buffer(const uint8_t* tx_buf, uint8_t* rx_buf, uint16_t len)
{
    for(uint16_t i = 0; i < len; i++){
        uint8_t out = tx_buf ? tx_buf[i] : 0xFF;
        uint8_t in  = SPI_transfer(out);
        if(rx_buf){
            rx_buf[i] = in;
        }
    }
}

void SPI_disable(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->spi->spcr.var &= ~((1 << SPE) | (1 << SPIE));
        irq()->spi->stc = NULL;
        dev()->cpu->prr0.var |= (1 << PRSPI);
    }
}

/*** EOF ***/

