/**********************************************************************
    ATMEGA32U4_TWI
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega32u4_twi.h"

/*** Define and Macro ***/
#define TWI_T_START                   0x08
#define TWI_T_REPEATSTART             0x10
// Status Codes for MASTER Transmitter Mode
#define TWI_M_SLAW_R_ACK              0x18
#define TWI_M_SLAW_R_NACK             0x20
#define TWI_M_DATABYTE_R_ACK          0x28
#define TWI_M_DATABYTE_R_NACK         0x30
#define TWI_ARBLSLAWDATABYTE          0x38
// Status Codes for Master Receiver Mode
#define TWI_ARBLSLARNACK              0x38
#define TWI_M_SLAR_R_ACK              0x40
#define TWI_M_SLAR_R_NACK             0x48
#define TWI_M_DATABYTE_T_ACK          0x50
#define TWI_M_DATABYTE_T_NACK         0x58
// Status Codes for SLAVE Receiver Mode
#define TWI_SR_OSLAW_T_ACK            0x60
#define TWI_MARBLSLARW_SR_OSLAW_T_ACK 0x68
#define TWI_SR_GCALL_T_ACK            0x70
#define TWI_MARBLSLARW_SR_GCALL_T_ACK 0x78
#define TWI_POSLAW_SR_DATABYTE_T_ACK  0x80
#define TWI_POSLAW_SR_DATABYTE_T_NACK 0x88
#define TWI_PGCALL_SR_DATABYTE_T_ACK  0x90
#define TWI_PGCALL_SR_DATABYTE_T_NACK 0x98
#define TWI_SR_STOPREPEATSTART        0xA0
// Status Codes for Slave Transmitter Mode
#define TWI_ST_OSLAR_T_ACK            0xA8
#define TWI_MARBLSLARW_ST_OSLAR_T_ACK 0xB0
#define TWI_ST_DATABYTE_R_ACK         0xB8
#define TWI_ST_DATABYTE_R_NACK        0xC0
#define TWI_ST_LASTDATABYTE_R_ACK     0xC8
// Miscellaneous States
#define TWI_TWINT_AT_ZERO             0xF8
#define TWI_BUS_ERROR                 0x00

// Masks & Timeout
#define TWI_IO_MASK                   0x03 // PD0 (SCL) and PD1 (SDA)
#define TWI_STATUS_MASK               0xF8
#define TWI_PRESCALER_MASK            0x03
#define TWI_TIMEOUT_TICKS             10000U

/*** Procedure and Function declaration ***/
void TWI_enable(uint8_t device_id, uint8_t prescaler);
void TWI_start(void);
void TWI_connect(uint8_t address, uint8_t rw);
void TWI_master_write(uint8_t data);
uint8_t TWI_master_read(uint8_t ack_nack);
void TWI_stop(void);
uint8_t TWI_status(void);
void TWI_interrupt(uint8_t enable);
void TWI_disable(void);
static void TWI_wait_twint(uint16_t nticks);

/*** Internal State ***/
static TWI_Handler atmega32u4_twi_setup = {
    // V-table
    .enable       = TWI_enable,
    .start        = TWI_start,
    .connect      = TWI_connect,
    .master_write = TWI_master_write,
    .master_read  = TWI_master_read,
    .stop         = TWI_stop,
    .status       = TWI_status,
    .interrupt    = TWI_interrupt,
    .disable      = TWI_disable
};

TWI_Handler* twi(void){ return &atmega32u4_twi_setup; }

/*** Procedure and Function definition ***/
void TWI_enable(uint8_t device_id, uint8_t prescaler)
{
    uint8_t cmd = 0x00;
    uint8_t twcr_init = (1 << TWEN);

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        // Power up TWI peripheral (PRTWI = bit 7 of PRR0)
        dev()->cpu->prr0.var &= ~(1 << PRTWI);

        if(device_id > 0 && device_id < 128){
            cmd = (device_id << 1) | (1 << TWGCE);
            twcr_init |= (1 << TWEA); // Enable ACK for own slave address & general call
        } else {
            cmd = (1 << TWGCE); // Master mode (no slave address, accept general call)
        }
        dev()->twi->twar.var = cmd;

        // Configure PD0 (SCL) and PD1 (SDA) as open-drain inputs with internal pull-ups
        dev()->portd->ddr.var  &= ~TWI_IO_MASK;
        dev()->portd->port.var |= TWI_IO_MASK;

        dev()->twi->twsr.var &= ~TWI_PRESCALER_MASK;
        switch(prescaler){
            case 1:
                break;
            case 4:
                dev()->twi->twsr.var |= (1 << TWPS0);
                break;
            case 16:
                dev()->twi->twsr.var |= (2 << TWPS0);
                break;
            case 64:
                dev()->twi->twsr.var |= (3 << TWPS0);
                break;
            default:
                prescaler = 1;
                break;
        }

        uint32_t ratio = F_CPU / TWI_SCL_CLOCK;
        uint32_t twbr_val = (ratio > 16UL) ? ((ratio - 16UL) / (2UL * prescaler)) : 10UL;
        if(twbr_val < 10UL)  twbr_val = 10UL;
        if(twbr_val > 255UL) twbr_val = 255UL;

        dev()->twi->twbr.var = (uint8_t)twbr_val;
        dev()->twi->twcr.var = twcr_init;
    }
}

void TWI_start(void)
{
    dev()->twi->twcr.var = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    TWI_wait_twint(TWI_TIMEOUT_TICKS);

    switch(TWI_status()){
        case TWI_T_START:
        case TWI_T_REPEATSTART:
            break;
        default:
            TWI_stop();
            break;
    }
}

void TWI_connect(uint8_t address, uint8_t rw)
{
    dev()->twi->twdr.var = (address << 1) | (rw ? 1 : 0);
    dev()->twi->twcr.var = (1 << TWINT) | (1 << TWEN);
    TWI_wait_twint(TWI_TIMEOUT_TICKS);

    switch(TWI_status()){
        case TWI_M_SLAW_R_ACK:
        case TWI_M_SLAR_R_ACK:
            break;
        default:
            TWI_stop();
            break;
    }
}

void TWI_master_write(uint8_t data)
{
    dev()->twi->twdr.var = data;
    dev()->twi->twcr.var = (1 << TWINT) | (1 << TWEN);
    TWI_wait_twint(TWI_TIMEOUT_TICKS);

    switch(TWI_status()){
        case TWI_M_DATABYTE_R_ACK:
            break;
        default:
            TWI_stop();
            break;
    }
}

uint8_t TWI_master_read(uint8_t ack_nack)
{
    uint8_t cmd = (1 << TWINT) | (1 << TWEN);
    if(ack_nack){
        cmd |= (1 << TWEA);
    }
    dev()->twi->twcr.var = cmd;
    TWI_wait_twint(TWI_TIMEOUT_TICKS);

    if(TWI_status() == TWI_ARBLSLARNACK){
        TWI_stop();
    }

    return dev()->twi->twdr.var;
}

void TWI_stop(void)
{
    dev()->twi->twcr.var = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);

    for(uint16_t i = 0; (dev()->twi->twcr.var & (1 << TWSTO)); i++){
        if(i > TWI_TIMEOUT_TICKS){
            break;
        }
    }
}

uint8_t TWI_status(void)
{
    return (dev()->twi->twsr.var & TWI_STATUS_MASK);
}

void TWI_interrupt(uint8_t enable)
{
    if(enable){
        dev()->twi->twcr.var = (dev()->twi->twcr.var & ~(1 << TWINT)) | (1 << TWIE) | (1 << TWEN);
        dev()->cpu->sreg.par.i = 1;
    } else {
        dev()->twi->twcr.var &= ~((1 << TWINT) | (1 << TWIE));
        irq()->twi->twi = NULL;
    }
}

void TWI_disable(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->twi->twcr.var = 0x00;
        irq()->twi->twi = NULL;
        dev()->cpu->prr0.var |= (1 << PRTWI);
    }
}

static void TWI_wait_twint(uint16_t nticks)
{
    for(uint16_t i = 0; !(dev()->twi->twcr.var & (1 << TWINT)); i++){
        if(i > nticks){
            break;
        }
    }
}

/*** EOF ***/

