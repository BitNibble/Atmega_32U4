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
void ADC_init(uint8_t ref, uint8_t div);
void ADC_reference(uint8_t ref);
void ADC_channel(uint8_t ch);
void ADC_prescaler(uint8_t div);
void ADC_left_adjust(uint8_t enable);
void ADC_highspeed(uint8_t enable);
void ADC_autotrigger(uint8_t enable, uint8_t source);
void ADC_digital_input(uint16_t mask);
void ADC_interrupt(uint8_t enable);
void ADC_start(void);
uint8_t ADC_busy(void);
uint16_t ADC_read(void);
uint16_t ADC_read_channel(uint8_t ch);
void ADC_enable(void);
void ADC_disable(void);

/*** Internal State ***/
static ADC_Handler atmega32u4_adc_setup = {
	// Callback
	.callback = {
		.conv_vect = NULL
	},
	// V-table
	.init          = ADC_init,
	.reference     = ADC_reference,
	.channel       = ADC_channel,
	.prescaler     = ADC_prescaler,
	.left_adjust   = ADC_left_adjust,
	.highspeed     = ADC_highspeed,
	.autotrigger   = ADC_autotrigger,
	.digital_input = ADC_digital_input,
	.interrupt     = ADC_interrupt,
	.start         = ADC_start,
	.busy          = ADC_busy,
	.read          = ADC_read,
	.read_channel  = ADC_read_channel,
	.enable        = ADC_enable,
	.disable       = ADC_disable
};

ADC_Handler* adc(void){ return &atmega32u4_adc_setup; }

/*** Procedure and Function definition ***/
void ADC_init(uint8_t ref, uint8_t div)
{
	// Power up ADC (PRADC = bit 0 of PRR0)
	dev()->cpu->prr0.var &= ~(1 << PRADC);

	ADC_reference(ref);
	ADC_prescaler(div);
	ADC_left_adjust(0);
	ADC_highspeed(0);
	ADC_autotrigger(0, 0);
	ADC_interrupt(0);
	ADC_enable();
}

void ADC_reference(uint8_t ref)
{
	switch(ref){
		case 0:
		dev()->adc->admux.par.refs = 0;
		break;
		case 1:
		dev()->adc->admux.par.refs = 1;
		break;
		case 2:
		case 3:
		dev()->adc->admux.par.refs = 3;
		break;
		default:
		dev()->adc->admux.par.refs = 1;
		break;
	}
}

void ADC_channel(uint8_t ch)
{
	switch(ch){
		// Single-ended external pins ADC0..ADC7 (MUX5 = 0)
		case 0: case 1: case 4: case 5: case 6: case 7:
		dev()->adc->admux.par.mux0_4 = ch;
		dev()->adc->adcsrb.par.mux5  = 0;
		break;
		// 1.1V Bandgap Reference (30) & 0V GND (31)
		case 30: case 31:
		dev()->adc->admux.par.mux0_4 = ch;
		dev()->adc->adcsrb.par.mux5  = 0;
		break;
		// Single-ended external pins ADC8..ADC13 (channels 8..13 or 32..37, MUX5 = 1)
		case 8: case 9: case 10: case 11: case 12: case 13:
		dev()->adc->admux.par.mux0_4 = (ch - 8);
		dev()->adc->adcsrb.par.mux5  = 1;
		break;
		case 32: case 33: case 34: case 35: case 36: case 37:
		dev()->adc->admux.par.mux0_4 = (ch - 32);
		dev()->adc->adcsrb.par.mux5  = 1;
		break;
		// Internal Temperature Sensor (channel 39)
		case 39:
		dev()->adc->admux.par.mux0_4 = 7;
		dev()->adc->adcsrb.par.mux5  = 1;
		break;
		default:
		break;
	}
}

void ADC_prescaler(uint8_t div)
{
	uint8_t reg = dev()->adc->adcsra.var & ~((1 << ADIF) | (0x07 << ADPS0));
	switch(div){
		case 2:   reg |= (1 << ADPS0); break;
		case 4:   reg |= (2 << ADPS0); break;
		case 8:   reg |= (3 << ADPS0); break;
		case 16:  reg |= (4 << ADPS0); break;
		case 32:  reg |= (5 << ADPS0); break;
		case 64:  reg |= (6 << ADPS0); break;
		case 128: reg |= (7 << ADPS0); break;
		default:  reg |= (7 << ADPS0); break;
	}
	dev()->adc->adcsra.var = reg;
}

void ADC_left_adjust(uint8_t enable)
{
	dev()->adc->admux.par.adlar = (enable ? 1 : 0);
}

void ADC_highspeed(uint8_t enable)
{
	dev()->adc->adcsrb.par.adhsm = (enable ? 1 : 0);
}

void ADC_autotrigger(uint8_t enable, uint8_t source)
{
	if(enable){
		dev()->adc->adcsrb.par.adts = (source & 0x0F);
		dev()->adc->adcsra.var = (dev()->adc->adcsra.var & ~(1 << ADIF)) | (1 << ADATE);
		} else {
		dev()->adc->adcsra.var &= ~((1 << ADIF) | (1 << ADATE));
	}
}

void ADC_digital_input(uint16_t mask)
{
	dev()->adc->didr0.var = (uint8_t)mask;
	dev()->adc->didr2.var = (uint8_t)(mask >> 8);
}

void ADC_interrupt(uint8_t enable)
{
	if(enable){
		dev()->adc->adcsra.var = (dev()->adc->adcsra.var & ~(1 << ADIF)) | (1 << ADIE);
		dev()->cpu->sreg.par.i = 1;
		} else {
		dev()->adc->adcsra.var &= ~((1 << ADIF) | (1 << ADIE));
	}
}

void ADC_start(void)
{
	dev()->adc->adcsra.var = (dev()->adc->adcsra.var & ~(1 << ADIF)) | (1 << ADSC);
}

uint8_t ADC_busy(void)
{
	return dev()->adc->adcsra.par.adsc;
}

uint16_t ADC_read(void)
{
	uint16_t val = dev()->adc->adc.var;
	dev()->adc->adcsra.var |= (1 << ADIF);
	return val;
}

uint16_t ADC_read_channel(uint8_t ch)
{
	ADC_channel(ch);
	ADC_start();
	while(ADC_busy());
	return ADC_read();
}

void ADC_enable(void)
{
	dev()->adc->adcsra.var = (dev()->adc->adcsra.var & ~(1 << ADIF)) | (1 << ADEN);
}

void ADC_disable(void)
{
	dev()->adc->adcsra.var &= ~((1 << ADIF) | (1 << ADEN));
}

/*** Interrupts ***/
ISR(ADC_vect)
{
	if(atmega32u4_adc_setup.callback.conv_vect){ atmega32u4_adc_setup.callback.conv_vect(); }
}

/*** EOF ***/

