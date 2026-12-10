/**********************************************************************
    ATMEGA32U4_ADC
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega32U4_adc.h"

/*** Procedure and Function declaration ***/
void ADC_reference(uint8_t ref);
void ADC_channel(uint8_t ch);
void ADC_prescaler(uint8_t div);
void ADC_highspeed(uint8_t enable);
void ADC_autotrigger(uint8_t enable, uint8_t source);
void ADC_interrupt(uint8_t enable);
void ADC_start(void);
uint8_t ADC_busy(void);
uint16_t ADC_read(void);
uint16_t ADC_read_channel(uint8_t ch);
void ADC_disable(void);

/*** Internal State ***/
static ADC_Handler atmega32u4_adc_setup = {
    // Callback
    .callback = {
        .adc_vect = NULL
    },
    // V-table
    .reference    = ADC_reference,
    .channel      = ADC_channel,
    .prescaler    = ADC_prescaler,
    .highspeed    = ADC_highspeed,
    .autotrigger  = ADC_autotrigger,
    .interrupt    = ADC_interrupt,
    .start        = ADC_start,
    .busy         = ADC_busy,
    .read         = ADC_read,
    .read_channel = ADC_read_channel,
    .disable      = ADC_disable
};

/*** Handler ***/
void adc_enable(uint8_t ref, uint8_t prescaler, uint8_t interrupt)
{
    // Power up ADC (PRADC = bit 0 of PRR0)
    dev()->cpu->prr0.var &= ~(1 << PRADC);

    // Clear control registers
    dev()->adc->adcsra.var = 0x00;
    dev()->adc->adcsrb.var = 0x00;
    dev()->adc->admux.var  = 0x00;

    ADC_reference(ref);
    ADC_prescaler(prescaler);
    ADC_channel(ADC_CH0);

    // Enable ADC hardware (ADEN)
    dev()->adc->adcsra.var |= (1 << ADEN);

    // Perform one dummy conversion to initialize analog circuitry
    ADC_start();
    while(ADC_busy());
    (void)ADC_read();

    ADC_interrupt(interrupt);
}

ADC_Handler* adc(void){ return &atmega32u4_adc_setup; }

/*** Procedure and Function definition ***/
void ADC_reference(uint8_t ref)
{
    dev()->adc->admux.var &= ~(3 << REFS0);
    switch(ref){
        case ADC_REF_AREF:
            break;
        case ADC_REF_AVCC:
            dev()->adc->admux.var |= (1 << REFS0);
            break;
        case ADC_REF_INTERNAL2V56:
            dev()->adc->admux.var |= ((1 << REFS1) | (1 << REFS0));
            break;
        default:
            dev()->adc->admux.var |= (1 << REFS0);
            break;
    }
}

void ADC_channel(uint8_t ch)
{
    // Configure MUX5 in ADCSRB (bit 5 of ch encodes MUX5)
    if(ch & 0x20){
        dev()->adc->adcsrb.var |= (1 << MUX5);
    } else {
        dev()->adc->adcsrb.var &= ~(1 << MUX5);
    }

    // Configure MUX4:0 in ADMUX
    dev()->adc->admux.var = (dev()->adc->admux.var & 0xE0) | (ch & 0x1F);

    // Configure pin as input (no pull-up) and disable digital input buffer (DIDR0 / DIDR2)
    switch(ch){
        case ADC_CH0:
            dev()->portf->ddr.var &= ~(1 << 0); dev()->portf->port.var &= ~(1 << 0);
            dev()->adc->didr0.var |= (1 << ADC0D);
            break;
        case ADC_CH1:
            dev()->portf->ddr.var &= ~(1 << 1); dev()->portf->port.var &= ~(1 << 1);
            dev()->adc->didr0.var |= (1 << ADC1D);
            break;
        case ADC_CH4:
            dev()->portf->ddr.var &= ~(1 << 4); dev()->portf->port.var &= ~(1 << 4);
            dev()->adc->didr0.var |= (1 << ADC4D);
            break;
        case ADC_CH5:
            dev()->portf->ddr.var &= ~(1 << 5); dev()->portf->port.var &= ~(1 << 5);
            dev()->adc->didr0.var |= (1 << ADC5D);
            break;
        case ADC_CH6:
            dev()->portf->ddr.var &= ~(1 << 6); dev()->portf->port.var &= ~(1 << 6);
            dev()->adc->didr0.var |= (1 << ADC6D);
            break;
        case ADC_CH7:
            dev()->portf->ddr.var &= ~(1 << 7); dev()->portf->port.var &= ~(1 << 7);
            dev()->adc->didr0.var |= (1 << ADC7D);
            break;
        case ADC_CH8:
            dev()->portd->ddr.var &= ~(1 << 4); dev()->portd->port.var &= ~(1 << 4);
            dev()->adc->didr2.var |= (1 << ADC8D);
            break;
        case ADC_CH9:
            dev()->portd->ddr.var &= ~(1 << 6); dev()->portd->port.var &= ~(1 << 6);
            dev()->adc->didr2.var |= (1 << ADC9D);
            break;
        case ADC_CH10:
            dev()->portd->ddr.var &= ~(1 << 7); dev()->portd->port.var &= ~(1 << 7);
            dev()->adc->didr2.var |= (1 << ADC10D);
            break;
        case ADC_CH11:
            dev()->portb->ddr.var &= ~(1 << 4); dev()->portb->port.var &= ~(1 << 4);
            dev()->adc->didr2.var |= (1 << ADC11D);
            break;
        case ADC_CH12:
            dev()->portb->ddr.var &= ~(1 << 5); dev()->portb->port.var &= ~(1 << 5);
            dev()->adc->didr2.var |= (1 << ADC12D);
            break;
        case ADC_CH13:
            dev()->portb->ddr.var &= ~(1 << 6); dev()->portb->port.var &= ~(1 << 6);
            dev()->adc->didr2.var |= (1 << ADC13D);
            break;
        default:
            // Internal channels (Temp sensor, 1.1V bandgap, GND) have no external pin
            break;
    }
}

void ADC_prescaler(uint8_t div)
{
    dev()->adc->adcsra.var &= ~(7 << ADPS0);
    switch(div){
        case 2:   dev()->adc->adcsra.var |= (1 << ADPS0); break;
        case 4:   dev()->adc->adcsra.var |= (2 << ADPS0); break;
        case 8:   dev()->adc->adcsra.var |= (3 << ADPS0); break;
        case 16:  dev()->adc->adcsra.var |= (4 << ADPS0); break;
        case 32:  dev()->adc->adcsra.var |= (5 << ADPS0); break;
        case 64:  dev()->adc->adcsra.var |= (6 << ADPS0); break;
        case 128: dev()->adc->adcsra.var |= (7 << ADPS0); break;
        default:  dev()->adc->adcsra.var |= (7 << ADPS0); break; // 125 kHz @ 16 MHz
    }
}

void ADC_highspeed(uint8_t enable)
{
    if(enable){
        dev()->adc->adcsrb.var |= (1 << ADHSM);
    } else {
        dev()->adc->adcsrb.var &= ~(1 << ADHSM);
    }
}

void ADC_autotrigger(uint8_t enable, uint8_t source)
{
    if(enable){
        dev()->adc->adcsrb.var = (dev()->adc->adcsrb.var & 0xF0) | (source & 0x0F);
        dev()->adc->adcsra.var |= (1 << ADATE);
    } else {
        dev()->adc->adcsra.var &= ~(1 << ADATE);
        dev()->adc->adcsrb.var &= 0xF0;
    }
}

void ADC_interrupt(uint8_t enable)
{
    // Clear any pending ADIF flag before enabling/disabling (W1C)
    dev()->adc->adcsra.var |= (1 << ADIF);
    if(enable){
        dev()->adc->adcsra.var |= (1 << ADIE);
        dev()->cpu->sreg.var |= (1 << 7);
    } else {
        dev()->adc->adcsra.var &= ~(1 << ADIE);
    }
}

void ADC_start(void)
{
    dev()->adc->adcsra.var |= (1 << ADSC);
}

uint8_t ADC_busy(void)
{
    return (dev()->adc->adcsra.var & (1 << ADSC)) ? 1 : 0;
}

uint16_t ADC_read(void)
{
    // U_word natively reads ADCL first, then ADCH
    return dev()->adc->adc.var;
}

uint16_t ADC_read_channel(uint8_t ch)
{
    ADC_channel(ch);

    // Discard first conversion after switching MUX/reference
    ADC_start();
    while(ADC_busy());
    (void)ADC_read();

    // Return accurate second conversion
    ADC_start();
    while(ADC_busy());
    return ADC_read();
}

void ADC_disable(void)
{
    dev()->adc->adcsra.var &= ~((1 << ADEN) | (1 << ADIE) | (1 << ADATE));
    dev()->cpu->prr0.var |= (1 << PRADC);
}

/*** Interrupts ***/
ISR(ADC_vect)
{
    if(atmega32u4_adc_setup.callback.adc_vect){
        atmega32u4_adc_setup.callback.adc_vect(dev()->adc->adc.var);
    }
}

/*** EOF ***/


