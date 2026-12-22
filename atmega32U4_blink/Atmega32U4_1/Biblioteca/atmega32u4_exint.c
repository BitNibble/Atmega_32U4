/**********************************************************************
    ATMEGA32U4_EXINT
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega32u4_exint.h"

/*** Procedure and Function declaration ***/
void EXINT_init(void);
void EXINT_int0(uint8_t sense);
void EXINT_int1(uint8_t sense);
void EXINT_int2(uint8_t sense);
void EXINT_int3(uint8_t sense);
void EXINT_int6(uint8_t sense);
void EXINT_disable(uint8_t int_num);
void EXINT_pcint0(uint8_t pin_mask);
void EXINT_pcint0_disable(uint8_t pin_mask);

/*** Internal State ***/
static EXINT_Handler atmega32u4_exint_setup = {
    // V-table
    .init           = EXINT_init,
    .int0           = EXINT_int0,
    .int1           = EXINT_int1,
    .int2           = EXINT_int2,
    .int3           = EXINT_int3,
    .int6           = EXINT_int6,
    .disable        = EXINT_disable,
    .pcint0         = EXINT_pcint0,
    .pcint0_disable = EXINT_pcint0_disable
};

EXINT_Handler* exint(void){ return &atmega32u4_exint_setup; }

/*** Procedure and Function definition ***/
void EXINT_init(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->exint->eimsk.var  = 0x00;
        dev()->exint->pcicr.var  = 0x00;
        dev()->exint->pcmsk0.var = 0x00;

        dev()->exint->eicra.var = 0x00;
        dev()->exint->eicrb.var = 0x00;

        dev()->exint->eifr.var  = (1 << INTF6) | (1 << INTF3) | (1 << INTF2) | (1 << INTF1) | (1 << INTF0);
        dev()->exint->pcifr.var = (1 << PCIF0);
    }
}

void EXINT_int0(uint8_t sense)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->exint->eimsk.var &= ~(1 << INT0);
        dev()->portd->ddr.var   &= ~(1 << 0);  // PD0 as input
        dev()->portd->port.var  |= (1 << 0);   // Enable internal pull-up
        dev()->exint->eicra.var  = (dev()->exint->eicra.var & ~(0x03 << ISC00)) | ((sense & 0x03) << ISC00);
        dev()->exint->eifr.var   = (1 << INTF0);
        dev()->exint->eimsk.var |= (1 << INT0);
    }
    dev()->cpu->sreg.par.i = 1;
}

void EXINT_int1(uint8_t sense)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->exint->eimsk.var &= ~(1 << INT1);
        dev()->portd->ddr.var   &= ~(1 << 1);  // PD1 as input
        dev()->portd->port.var  |= (1 << 1);   // Enable internal pull-up
        dev()->exint->eicra.var  = (dev()->exint->eicra.var & ~(0x03 << ISC10)) | ((sense & 0x03) << ISC10);
        dev()->exint->eifr.var   = (1 << INTF1);
        dev()->exint->eimsk.var |= (1 << INT1);
    }
    dev()->cpu->sreg.par.i = 1;
}

void EXINT_int2(uint8_t sense)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->exint->eimsk.var &= ~(1 << INT2);
        dev()->portd->ddr.var   &= ~(1 << 2);  // PD2 as input
        dev()->portd->port.var  |= (1 << 2);   // Enable internal pull-up
        dev()->exint->eicra.var  = (dev()->exint->eicra.var & ~(0x03 << ISC20)) | ((sense & 0x03) << ISC20);
        dev()->exint->eifr.var   = (1 << INTF2);
        dev()->exint->eimsk.var |= (1 << INT2);
    }
    dev()->cpu->sreg.par.i = 1;
}

void EXINT_int3(uint8_t sense)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->exint->eimsk.var &= ~(1 << INT3);
        dev()->portd->ddr.var   &= ~(1 << 3);  // PD3 as input
        dev()->portd->port.var  |= (1 << 3);   // Enable internal pull-up
        dev()->exint->eicra.var  = (dev()->exint->eicra.var & ~(0x03 << ISC30)) | ((sense & 0x03) << ISC30);
        dev()->exint->eifr.var   = (1 << INTF3);
        dev()->exint->eimsk.var |= (1 << INT3);
    }
    dev()->cpu->sreg.par.i = 1;
}

void EXINT_int6(uint8_t sense)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->exint->eimsk.var &= ~(1 << INT6);
        dev()->porte->ddr.var   &= ~(1 << 6);  // PE6 as input
        dev()->porte->port.var  |= (1 << 6);   // Enable internal pull-up
        dev()->exint->eicrb.var  = (dev()->exint->eicrb.var & ~(0x03 << ISC60)) | ((sense & 0x03) << ISC60);
        dev()->exint->eifr.var   = (1 << INTF6);
        dev()->exint->eimsk.var |= (1 << INT6);
    }
    dev()->cpu->sreg.par.i = 1;
}

void EXINT_disable(uint8_t int_num)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        switch(int_num){
            case 0:
                dev()->exint->eimsk.var &= ~(1 << INT0);
                irq()->exti->int0 = NULL;
                break;
            case 1:
                dev()->exint->eimsk.var &= ~(1 << INT1);
                irq()->exti->int1 = NULL;
                break;
            case 2:
                dev()->exint->eimsk.var &= ~(1 << INT2);
                irq()->exti->int2 = NULL;
                break;
            case 3:
                dev()->exint->eimsk.var &= ~(1 << INT3);
                irq()->exti->int3 = NULL;
                break;
            case 6:
                dev()->exint->eimsk.var &= ~(1 << INT6);
                irq()->exti->int6 = NULL;
                break;
            default:
                break;
        }
    }
}

void EXINT_pcint0(uint8_t pin_mask)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->portb->ddr.var   &= ~pin_mask;  // PB pins as inputs
        dev()->portb->port.var  |= pin_mask;   // Enable internal pull-ups
        dev()->exint->pcmsk0.var |= pin_mask;
        dev()->exint->pcifr.var  = (1 << PCIF0);
        dev()->exint->pcicr.var |= (1 << PCIE0);
    }
    dev()->cpu->sreg.par.i = 1;
}

void EXINT_pcint0_disable(uint8_t pin_mask)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        dev()->exint->pcmsk0.var &= ~pin_mask;
        if(dev()->exint->pcmsk0.var == 0x00){
            dev()->exint->pcicr.var &= ~(1 << PCIE0);
            irq()->pcint->pcint0 = NULL;
        }
    }
}

/*** EOF ***/

