/**********************************************************************
ATMEGA32U4_TIMER3
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     27/10/2025
**********************************************************************/
/*** Library ***/
#include "atmega32U4_timer3.h"

/*** Procedure and Function declaration ***/
void TIMER_COUNTER3_wavegenmode(uint8_t wavegenmode);
void TIMER_COUNTER3_clear_wavegenmode(void);
void TIMER_COUNTER3_interrupt(uint8_t interrupt);
void TIMER_COUNTER3_clear_interrupt(void);
void TIMER_COUNTER3_compoutmodeA(uint8_t compoutmode);
void TIMER_COUNTER3_compoutmodeB(uint8_t compoutmode);
void TIMER_COUNTER3_compoutmodeC(uint8_t compoutmode);
void TIMER_COUNTER3_clear_compoutmode(void);
void TIMER_COUNTER3_compareA(uint16_t compare);
void TIMER_COUNTER3_compareB(uint16_t compare);
void TIMER_COUNTER3_compareC(uint16_t compare);
void TIMER_COUNTER3_icr(uint16_t top);
uint8_t TIMER_COUNTER3_start(uint16_t prescaler);
uint8_t TIMER_COUNTER3_stop(void);

/*** Internal State ***/
static TC3_Handler atmega32u4_tc3_setup = {
	// Callback
	.callback = {
		.capt_vect  = NULL,
		.compa_vect = NULL,
		.compb_vect = NULL,
		.compc_vect = NULL,
		.ovf_vect   = NULL
	},
	// V-table
	.wavegenmode       = TIMER_COUNTER3_wavegenmode,
	.clear_wavegenmode = TIMER_COUNTER3_clear_wavegenmode,
	.interrupt         = TIMER_COUNTER3_interrupt,
	.clear_interrupt   = TIMER_COUNTER3_clear_interrupt,
	.compoutmodeA      = TIMER_COUNTER3_compoutmodeA,
	.compoutmodeB      = TIMER_COUNTER3_compoutmodeB,
	.compoutmodeC      = TIMER_COUNTER3_compoutmodeC,
	.clear_compoutmode = TIMER_COUNTER3_clear_compoutmode,
	.compareA          = TIMER_COUNTER3_compareA,
	.compareB          = TIMER_COUNTER3_compareB,
	.compareC          = TIMER_COUNTER3_compareC,
	.icr               = TIMER_COUNTER3_icr,
	.start             = TIMER_COUNTER3_start,
	.stop              = TIMER_COUNTER3_stop
};
uint8_t timer3_state;

/*** Handler ***/
void tc3_enable(uint8_t wavegenmode, uint8_t interrupt)
{
	timer3_state = 0;

	// Power up Timer 3 (PRTIM3 is bit 3 of PRR1)
	dev()->cpu->prr1.var &= ~(1 << PRTIM3);

	/* Clear Waveform Generation Mode */
	TIMER_COUNTER3_clear_wavegenmode();

	/* Clear interrupts */
	TIMER_COUNTER3_clear_interrupt();

	/* Clear Compare Output Mode */
	TIMER_COUNTER3_clear_compoutmode();

	/* Clear Output Compare Registers (High byte first, atomic) */
	TIMER_COUNTER3_compareA(0xFFFF);
	TIMER_COUNTER3_compareB(0xFFFF);
	TIMER_COUNTER3_compareC(0xFFFF);

	TIMER_COUNTER3_wavegenmode(wavegenmode);
	TIMER_COUNTER3_interrupt(interrupt);
}
TC3_Handler* tc3(void){ return &atmega32u4_tc3_setup; }

/*** Procedure and Function definition ***/
void TIMER_COUNTER3_wavegenmode(uint8_t wavegenmode)
{
	TIMER_COUNTER3_clear_wavegenmode();
	switch(wavegenmode){
		// Normal - 0xFFFF Immediate MAX
		case 0:
		break;
		// PWM, Phase Correct, 8-bit - 0x00FF TOP BOTTOM
		case 1:
		dev()->tc3->tccr3a.var |= (1 << WGM30);
		break;
		// PWM, Phase Correct, 9-bit - 0x01FF TOP BOTTOM
		case 2:
		dev()->tc3->tccr3a.var |= (1 << WGM31);
		break;
		// PWM, Phase Correct, 10-bit - 0x03FF TOP BOTTOM
		case 3:
		dev()->tc3->tccr3a.var |= ((1 << WGM31) | (1 << WGM30));
		break;
		// CTC - OCR3A Immediate MAX
		case 4:
		dev()->tc3->tccr3b.var |= (1 << WGM32);
		break;
		// Fast PWM, 8-bit - 0x00FF TOP TOP
		case 5:
		dev()->tc3->tccr3a.var |= (1 << WGM30);
		dev()->tc3->tccr3b.var |= (1 << WGM32);
		break;
		// Fast PWM, 9-bit - 0x01FF TOP TOP
		case 6:
		dev()->tc3->tccr3a.var |= (1 << WGM31);
		dev()->tc3->tccr3b.var |= (1 << WGM32);
		break;
		// Fast PWM, 10-bit - 0x03FF TOP TOP
		case 7:
		dev()->tc3->tccr3a.var |= ((1 << WGM31) | (1 << WGM30));
		dev()->tc3->tccr3b.var |= (1 << WGM32);
		break;
		// PWM, Phase and Frequency Correct - ICR3 BOTTOM BOTTOM
		case 8:
		dev()->tc3->tccr3b.var |= (1 << WGM33);
		break;
		// PWM, Phase and Frequency Correct - OCR3A BOTTOM BOTTOM
		case 9:
		dev()->tc3->tccr3a.var |= (1 << WGM30);
		dev()->tc3->tccr3b.var |= (1 << WGM33);
		break;
		// PWM, Phase Correct - ICR3 TOP BOTTOM
		case 10:
		dev()->tc3->tccr3a.var |= (1 << WGM31);
		dev()->tc3->tccr3b.var |= (1 << WGM33);
		break;
		// PWM, Phase Correct - OCR3A TOP BOTTOM
		case 11:
		dev()->tc3->tccr3a.var |= ((1 << WGM31) | (1 << WGM30));
		dev()->tc3->tccr3b.var |= (1 << WGM33);
		break;
		// CTC - ICR3 Immediate MAX
		case 12:
		dev()->tc3->tccr3b.var |= ((1 << WGM33) | (1 << WGM32));
		break;
		// Fast PWM - ICR3 TOP TOP
		case 14:
		dev()->tc3->tccr3a.var |= (1 << WGM31);
		dev()->tc3->tccr3b.var |= ((1 << WGM33) | (1 << WGM32));
		break;
		// Fast PWM - OCR3A TOP TOP
		case 15:
		dev()->tc3->tccr3a.var |= ((1 << WGM31) | (1 << WGM30));
		dev()->tc3->tccr3b.var |= ((1 << WGM33) | (1 << WGM32));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER3_clear_wavegenmode(void)
{
	dev()->tc3->tccr3a.var &= ~((1 << WGM31) | (1 << WGM30));
	dev()->tc3->tccr3b.var &= ~((1 << WGM33) | (1 << WGM32));
}

void TIMER_COUNTER3_interrupt(uint8_t interrupt)
{
	switch(interrupt){
		case 0:
		break;
		case 1:
		dev()->tc3->timsk3.var |= (1 << TOIE3);
		break;
		case 2:
		dev()->tc3->timsk3.var |= (1 << OCIE3A);
		break;
		case 3:
		dev()->tc3->timsk3.var |= (1 << OCIE3B);
		break;
		case 4:
		dev()->tc3->timsk3.var |= (1 << OCIE3C);
		break;
		case 5:
		dev()->tc3->timsk3.var |= (1 << ICIE3);
		break;
		default:
		break;
	}
	dev()->cpu->sreg.var |= (1 << 7);
}
void TIMER_COUNTER3_clear_interrupt(void)
{
	dev()->tc3->timsk3.var &= ~((1 << ICIE3) | (1 << OCIE3C) | (1 << OCIE3B) | (1 << OCIE3A) | (1 << TOIE3));
	dev()->tc3->tifr3.var = (1 << ICF3) | (1 << OCF3C) | (1 << OCF3B) | (1 << OCF3A) | (1 << TOV3);
}

uint8_t TIMER_COUNTER3_start(uint16_t prescaler)
{
	if(!timer3_state){
		dev()->tc3->tccr3b.var &= ~(7 << CS30); /* stop timer */
		switch(prescaler){
			case 1:    dev()->tc3->tccr3b.var |= (1 << CS30); break;
			case 8:    dev()->tc3->tccr3b.var |= (1 << CS31); break;
			case 64:   dev()->tc3->tccr3b.var |= (3 << CS30); break;
			case 256:  dev()->tc3->tccr3b.var |= (1 << CS32); break;
			case 1024: dev()->tc3->tccr3b.var |= (5 << CS30); break;
			case 6:    dev()->tc3->tccr3b.var |= (6 << CS30); break; /* ext clock falling */
			case 7:    dev()->tc3->tccr3b.var |= (7 << CS30); break; /* ext clock rising */
			default:   dev()->tc3->tccr3b.var |= (5 << CS30); break;
		}
		timer3_state = 85;
	}
	return timer3_state;
}

void TIMER_COUNTER3_compoutmodeA(uint8_t compoutmode)
{
	dev()->tc3->tccr3a.var &= ~(3 << COM3A0);
	switch(compoutmode){
		case 0:
		break;
		case 1:
		dev()->portc->ddr.var |= 0x40; /* PC6 = OC3A */
		dev()->tc3->tccr3a.var |= (1 << COM3A0);
		break;
		case 2:
		dev()->portc->ddr.var |= 0x40;
		dev()->tc3->tccr3a.var |= (1 << COM3A1);
		break;
		case 3:
		dev()->portc->ddr.var |= 0x40;
		dev()->tc3->tccr3a.var |= ((1 << COM3A0) | (1 << COM3A1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER3_compoutmodeB(uint8_t compoutmode)
{
	/* Note: OC3B has no external output pin on ATmega32U4 (internal compare only) */
	dev()->tc3->tccr3a.var &= ~(3 << COM3B0);
	switch(compoutmode){
		case 0:
		break;
		case 1:
		dev()->tc3->tccr3a.var |= (1 << COM3B0);
		break;
		case 2:
		dev()->tc3->tccr3a.var |= (1 << COM3B1);
		break;
		case 3:
		dev()->tc3->tccr3a.var |= ((1 << COM3B0) | (1 << COM3B1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER3_compoutmodeC(uint8_t compoutmode)
{
	/* Note: OC3C has no external output pin on ATmega32U4 (internal compare only) */
	dev()->tc3->tccr3a.var &= ~(3 << COM3C0);
	switch(compoutmode){
		case 0:
		break;
		case 1:
		dev()->tc3->tccr3a.var |= (1 << COM3C0);
		break;
		case 2:
		dev()->tc3->tccr3a.var |= (1 << COM3C1);
		break;
		case 3:
		dev()->tc3->tccr3a.var |= ((1 << COM3C0) | (1 << COM3C1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER3_clear_compoutmode(void)
{
	dev()->tc3->tccr3a.var &= ~(3 << COM3A0);
	dev()->tc3->tccr3a.var &= ~(3 << COM3B0);
	dev()->tc3->tccr3a.var &= ~(3 << COM3C0);
}

void TIMER_COUNTER3_compareA(uint16_t compare)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc3->ocr3a.par.h = (uint8_t)(compare >> 8);
		dev()->tc3->ocr3a.par.l = (uint8_t)compare;
	}
}
void TIMER_COUNTER3_compareB(uint16_t compare)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc3->ocr3b.par.h = (uint8_t)(compare >> 8);
		dev()->tc3->ocr3b.par.l = (uint8_t)compare;
	}
}
void TIMER_COUNTER3_compareC(uint16_t compare)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc3->ocr3c.par.h = (uint8_t)(compare >> 8);
		dev()->tc3->ocr3c.par.l = (uint8_t)compare;
	}
}
void TIMER_COUNTER3_icr(uint16_t top)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc3->icr3.par.h = (uint8_t)(top >> 8);
		dev()->tc3->icr3.par.l = (uint8_t)top;
	}
}
uint8_t TIMER_COUNTER3_stop(void)
{
	dev()->tc3->tccr3b.var &= ~(7 << CS30); /* No clock source (stop) */
	timer3_state = 0;
	return timer3_state;
}
/*** Interrupts (AVR-GCC ISR names kept identical) ***/
ISR(TIMER3_CAPT_vect)
{
	if(atmega32u4_tc3_setup.callback.capt_vect){ atmega32u4_tc3_setup.callback.capt_vect(); }
}
ISR(TIMER3_COMPA_vect)
{
	if(atmega32u4_tc3_setup.callback.compa_vect){ atmega32u4_tc3_setup.callback.compa_vect(); }
}
ISR(TIMER3_COMPB_vect)
{
	if(atmega32u4_tc3_setup.callback.compb_vect){ atmega32u4_tc3_setup.callback.compb_vect(); }
}
ISR(TIMER3_COMPC_vect)
{
	if(atmega32u4_tc3_setup.callback.compc_vect){ atmega32u4_tc3_setup.callback.compc_vect(); }
}
ISR(TIMER3_OVF_vect)
{
	if(atmega32u4_tc3_setup.callback.ovf_vect){ atmega32u4_tc3_setup.callback.ovf_vect(); }
}
/*** EOF ***/

