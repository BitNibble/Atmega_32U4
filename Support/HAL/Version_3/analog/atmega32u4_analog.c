/*************************************************************************
    ATMEGA32U4_ANALOG (Interrupt-Driven Multi-Channel Oversampled ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
*************************************************************************/
/*** Library ***/
#include "atmega32u4_analog.h"
#include <stdarg.h>

/*** Variable ***/
static ANALOG_Handler setup_analog;

static volatile int ADC_VALUE[ADC_MAX_CHANNEL];
static volatile uint8_t ADC_CHANNEL_LIST[ADC_MAX_CHANNEL];
static volatile uint8_t ADC_N_CHANNEL;
static volatile uint8_t ADC_SELECTOR;
static volatile uint16_t adc_sample;
static volatile uint8_t adc_n_sample;

/*** Procedure and Function declaration ***/
int ANALOG_read(int selection);
void ANALOG_disable(void);
static void ANALOG_select_mux(uint8_t ch);
static void ADC_COMPLETE_ISR(void);

/*** Helper: Route MUX[5:0] for ATmega32U4 channels ***/
static void ANALOG_select_mux(uint8_t ch)
{
	switch(ch){
		// Single-ended ADC0..1, ADC4..7 (PF0..1, PF4..7 -> MUX5 = 0)
		case 0: case 1: case 4: case 5: case 6: case 7:
			dev()->adc->admux.par.mux0_4 = ch;
			dev()->adc->adcsrb.par.mux5  = 0;
			break;
		// 1.1V Bandgap (30) & 0V GND (31)
		case 30: case 31:
			dev()->adc->admux.par.mux0_4 = ch;
			dev()->adc->adcsrb.par.mux5  = 0;
			break;
		// Single-ended ADC8..13 (channels 8..13 or 32..37 -> MUX5 = 1)
		case 8: case 9: case 10: case 11: case 12: case 13:
			dev()->adc->admux.par.mux0_4 = (ch - 8);
			dev()->adc->adcsrb.par.mux5  = 1;
			break;
		case 32: case 33: case 34: case 35: case 36: case 37:
			dev()->adc->admux.par.mux0_4 = (ch - 32);
			dev()->adc->adcsrb.par.mux5  = 1;
			break;
		// Internal Temperature Sensor (channel 39 -> MUX5 = 1, MUX[4:0] = 7)
		case 39:
			dev()->adc->admux.par.mux0_4 = 7;
			dev()->adc->adcsrb.par.mux5  = 1;
			break;
		default:
			break;
	}
}

/*** Handler ***/
ANALOG_Handler analog_enable(uint8_t Vreff, uint8_t Divfactor, int n_channel, ...)
{
	va_list list;

	if(n_channel <= 0){
		n_channel = 1;
	} else if(n_channel > ADC_MAX_CHANNEL){
		n_channel = ADC_MAX_CHANNEL;
	}

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		// Power up ADC (PRADC = bit 0 of PRR0) & release ACME multiplexer override
		dev()->cpu->prr0.var &= ~(1 << PRADC);
		dev()->adc->adcsrb.par.acme = 0;

		ADC_N_CHANNEL = (uint8_t)n_channel;
		ADC_SELECTOR  = 0;
		adc_n_sample  = 0;
		adc_sample    = 0;

		// Voltage Reference (0 = AREF, 1 = AVcc, 2/3 = Internal 2.56V)
		dev()->adc->admux.var &= ~(3 << REFS0);
		switch(Vreff){
			case 0:
				setup_analog.par.VREFF = 0;
				break;
			case 1:
				dev()->adc->admux.var |= (1 << REFS0);
				setup_analog.par.VREFF = 1;
				break;
			case 2:
			case 3:
				dev()->adc->admux.var |= (3 << REFS0);
				setup_analog.par.VREFF = 3;
				break;
			default:
				dev()->adc->admux.var |= (1 << REFS0);
				setup_analog.par.VREFF = 1;
				break;
		}

		// Right-adjust 10-bit result
		dev()->adc->admux.var &= ~(1 << ADLAR);

		// Parse channel list & configure corresponding pins as high-Z analog inputs
		va_start(list, n_channel);
		for(uint8_t i = 0; i < ADC_N_CHANNEL; i++){
			uint8_t ch = (uint8_t)va_arg(list, int);
			ADC_CHANNEL_LIST[i] = ch;
			ADC_VALUE[i] = 0;

			switch(ch){
				case 0: case 1: case 4: case 5: case 6: case 7:
					// PF0..PF7 (ADC0..ADC7)
					dev()->portf->ddr.var  &= ~(1 << ch);
					dev()->portf->port.var &= ~(1 << ch);
					dev()->adc->didr0.var  |= (1 << ch);
					break;
				case 8: case 32: // PD4 (ADC8)
					dev()->portd->ddr.var  &= ~(1 << 4);
					dev()->portd->port.var &= ~(1 << 4);
					dev()->adc->didr2.var  |= (1 << ADC8D);
					break;
				case 9: case 33: // PD6 (ADC9)
					dev()->portd->ddr.var  &= ~(1 << 6);
					dev()->portd->port.var &= ~(1 << 6);
					dev()->adc->didr2.var  |= (1 << ADC9D);
					break;
				case 10: case 34: // PD7 (ADC10)
					dev()->portd->ddr.var  &= ~(1 << 7);
					dev()->portd->port.var &= ~(1 << 7);
					dev()->adc->didr2.var  |= (1 << ADC10D);
					break;
				case 11: case 35: // PB4 (ADC11)
					dev()->portb->ddr.var  &= ~(1 << 4);
					dev()->portb->port.var &= ~(1 << 4);
					dev()->adc->didr2.var  |= (1 << ADC11D);
					break;
				case 12: case 36: // PB5 (ADC12)
					dev()->portb->ddr.var  &= ~(1 << 5);
					dev()->portb->port.var &= ~(1 << 5);
					dev()->adc->didr2.var  |= (1 << ADC12D);
					break;
				case 13: case 37: // PB6 (ADC13)
					dev()->portb->ddr.var  &= ~(1 << 6);
					dev()->portb->port.var &= ~(1 << 6);
					dev()->adc->didr2.var  |= (1 << ADC13D);
					break;
				default:
					break;
			}
		}
		va_end(list);

		// Select initial channel
		ANALOG_select_mux(ADC_CHANNEL_LIST[0]);

		// Prescaler
		dev()->adc->adcsra.var &= ~(7 << ADPS0);
		switch(Divfactor){
			case 2:
				dev()->adc->adcsra.var |= (1 << ADPS0);
				setup_analog.par.DIVISION_FACTOR = 2;
				break;
			case 4:
				dev()->adc->adcsra.var |= (1 << ADPS1);
				setup_analog.par.DIVISION_FACTOR = 4;
				break;
			case 8:
				dev()->adc->adcsra.var |= (3 << ADPS0);
				setup_analog.par.DIVISION_FACTOR = 8;
				break;
			case 16:
				dev()->adc->adcsra.var |= (1 << ADPS2);
				setup_analog.par.DIVISION_FACTOR = 16;
				break;
			case 32:
				dev()->adc->adcsra.var |= (5 << ADPS0);
				setup_analog.par.DIVISION_FACTOR = 32;
				break;
			case 64:
				dev()->adc->adcsra.var |= (6 << ADPS0);
				setup_analog.par.DIVISION_FACTOR = 64;
				break;
			case 128:
			default:
				dev()->adc->adcsra.var |= (7 << ADPS0);
				setup_analog.par.DIVISION_FACTOR = 128;
				break;
		}

		// Register callback with central IRQ layer
		irq()->adc->complete = ADC_COMPLETE_ISR;

		// V-table
		setup_analog.read    = ANALOG_read;
		setup_analog.disable = ANALOG_disable;

		// Enable ADC, clear stale ADIF, enable ADC interrupt, and start first conversion
		dev()->adc->adcsra.var &= ~(1 << ADATE);
		dev()->adc->adcsra.var |= (1 << ADEN) | (1 << ADIF) | (1 << ADIE) | (1 << ADSC);
	}

	dev()->cpu->sreg.par.i = 1;

	return setup_analog;
}

ANALOG_Handler* analog(void){ return &setup_analog; }

/*** Procedure and Function definition ***/
int ANALOG_read(int selection)
{
	int val;

	if(selection < 0 || selection >= ADC_N_CHANNEL){
		return 0;
	}

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		val = ADC_VALUE[selection];
	}
	return val;
}

void ANALOG_disable(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->adc->adcsra.var &= ~((1 << ADEN) | (1 << ADIE) | (1 << ADIF));
		irq()->adc->complete = NULL;
		dev()->cpu->prr0.var |= (1 << PRADC);
	}
}

/*** Interrupt ***/
static void ADC_COMPLETE_ISR(void)
{
	uint16_t raw = dev()->adc->adc.var;

	adc_sample += raw;
	adc_n_sample++;

	if(adc_n_sample >= (1 << ADC_NUMBER_SAMPLE)){
		ADC_VALUE[ADC_SELECTOR] = (int)(adc_sample >> ADC_NUMBER_SAMPLE);
		adc_sample   = 0;
		adc_n_sample = 0;

		if((ADC_SELECTOR + 1) < ADC_N_CHANNEL){
			ADC_SELECTOR++;
		} else {
			ADC_SELECTOR = 0;
		}
		ANALOG_select_mux(ADC_CHANNEL_LIST[ADC_SELECTOR]);
	}

	// Automatically trigger next conversion in background
	dev()->adc->adcsra.var |= (1 << ADSC);
}

/*** EOF ***/

