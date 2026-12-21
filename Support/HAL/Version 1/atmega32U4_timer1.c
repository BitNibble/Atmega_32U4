/**********************************************************************
ATMEGA32U4_TIMER1
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     26/10/2025
**********************************************************************/
/*** Library ***/
#include "atmega32U4_timer1.h"

/*** Procedure and Function declaration ***/
void TIMER_COUNTER1_wavegenmode(uint8_t wavegenmode);
void TIMER_COUNTER1_clear_wavegenmode(void);
void TIMER_COUNTER1_interrupt(uint8_t interrupt);
void TIMER_COUNTER1_clear_interrupt(void);
void TIMER_COUNTER1_compoutmodeA(uint8_t compoutmode);
void TIMER_COUNTER1_compoutmodeB(uint8_t compoutmode);
void TIMER_COUNTER1_compoutmodeC(uint8_t compoutmode);
void TIMER_COUNTER1_clear_compoutmode(void);
void TIMER_COUNTER1_compareA(uint16_t compare);
void TIMER_COUNTER1_compareB(uint16_t compare);
void TIMER_COUNTER1_compareC(uint16_t compare);
void TIMER_COUNTER1_icr(uint16_t top);
uint8_t TIMER_COUNTER1_start(uint16_t prescaler);
uint8_t TIMER_COUNTER1_stop(void);

/*** Internal State ***/
static TC1_Handler atmega32u4_tc1_setup = {
	// Callback
	.callback = {
		.capt_vect  = NULL,
		.compa_vect = NULL,
		.compb_vect = NULL,
		.compc_vect = NULL,
		.ovf_vect   = NULL
	},
	// V-table
	.wavegenmode       = TIMER_COUNTER1_wavegenmode,
	.clear_wavegenmode = TIMER_COUNTER1_clear_wavegenmode,
	.interrupt         = TIMER_COUNTER1_interrupt,
	.clear_interrupt   = TIMER_COUNTER1_clear_interrupt,
	.compoutmodeA      = TIMER_COUNTER1_compoutmodeA,
	.compoutmodeB      = TIMER_COUNTER1_compoutmodeB,
	.compoutmodeC      = TIMER_COUNTER1_compoutmodeC,
	.clear_compoutmode = TIMER_COUNTER1_clear_compoutmode,
	.compareA          = TIMER_COUNTER1_compareA,
	.compareB          = TIMER_COUNTER1_compareB,
	.compareC          = TIMER_COUNTER1_compareC,
	.icr               = TIMER_COUNTER1_icr,
	.start             = TIMER_COUNTER1_start,
	.stop              = TIMER_COUNTER1_stop
};
uint8_t timer1_state;

/*** Handler ***/
void tc1_enable(uint8_t wavegenmode, uint8_t interrupt)
{
	timer1_state = 0;

	// Power up Timer 1
	dev()->cpu->prr0.var &= ~(1 << PRTIM1);

	/* Clear Waveform Generation Mode */
	TIMER_COUNTER1_clear_wavegenmode();

	/* Clear interrupts */
	TIMER_COUNTER1_clear_interrupt();

	/* Clear Compare Output Mode */
	TIMER_COUNTER1_clear_compoutmode();

	/* Clear Output Compare Registers */
	dev()->tc1->ocr1a.var = 0xFFFF;
	dev()->tc1->ocr1b.var = 0xFFFF;
	dev()->tc1->ocr1c.var = 0xFFFF;

	TIMER_COUNTER1_wavegenmode(wavegenmode);
	TIMER_COUNTER1_interrupt(interrupt);
}
TC1_Handler* tc1(void){ return &atmega32u4_tc1_setup; }

/*** Procedure and Function definition ***/
void TIMER_COUNTER1_wavegenmode(uint8_t wavegenmode)
{
	TIMER_COUNTER1_clear_wavegenmode();
	switch(wavegenmode){
		// Normal - 0xFFFF Immediate MAX
		case 0:
		break;
		// PWM, Phase Correct, 8-bit - 0x00FF TOP BOTTOM
		case 1:
		dev()->tc1->tccr1a.var |= (1 << WGM10);
		break;
		// PWM, Phase Correct, 9-bit - 0x01FF TOP BOTTOM
		case 2:
		dev()->tc1->tccr1a.var |= (1 << WGM11);
		break;
		// PWM, Phase Correct, 10-bit - 0x03FF TOP BOTTOM
		case 3:
		dev()->tc1->tccr1a.var |= ((1 << WGM11) | (1 << WGM10));
		break;
		// CTC - OCR1A Immediate MAX
		case 4:
		dev()->tc1->tccr1b.var |= (1 << WGM12);
		break;
		// Fast PWM, 8-bit - 0x00FF TOP TOP
		case 5:
		dev()->tc1->tccr1a.var |= (1 << WGM10);
		dev()->tc1->tccr1b.var |= (1 << WGM12);
		break;
		// Fast PWM, 9-bit - 0x01FF TOP TOP
		case 6:
		dev()->tc1->tccr1a.var |= (1 << WGM11);
		dev()->tc1->tccr1b.var |= (1 << WGM12);
		break;
		// Fast PWM, 10-bit - 0x03FF TOP TOP
		case 7:
		dev()->tc1->tccr1a.var |= ((1 << WGM11) | (1 << WGM10));
		dev()->tc1->tccr1b.var |= (1 << WGM12);
		break;
		// PWM, Phase and Frequency Correct - ICR1 BOTTOM BOTTOM
		case 8:
		dev()->tc1->tccr1b.var |= (1 << WGM13);
		break;
		// PWM, Phase and Frequency Correct - OCR1A BOTTOM BOTTOM
		case 9:
		dev()->tc1->tccr1a.var |= (1 << WGM10);
		dev()->tc1->tccr1b.var |= (1 << WGM13);
		break;
		// PWM, Phase Correct - ICR1 TOP BOTTOM
		case 10:
		dev()->tc1->tccr1a.var |= (1 << WGM11);
		dev()->tc1->tccr1b.var |= (1 << WGM13);
		break;
		// PWM, Phase Correct - OCR1A TOP BOTTOM
		case 11:
		dev()->tc1->tccr1a.var |= ((1 << WGM11) | (1 << WGM10));
		dev()->tc1->tccr1b.var |= (1 << WGM13);
		break;
		// CTC - ICR1 Immediate MAX
		case 12:
		dev()->tc1->tccr1b.var |= ((1 << WGM13) | (1 << WGM12));
		break;
		// Fast PWM - ICR1 TOP TOP
		case 14:
		dev()->tc1->tccr1a.var |= (1 << WGM11);
		dev()->tc1->tccr1b.var |= ((1 << WGM13) | (1 << WGM12));
		break;
		// Fast PWM - OCR1A TOP TOP
		case 15:
		dev()->tc1->tccr1a.var |= ((1 << WGM11) | (1 << WGM10));
		dev()->tc1->tccr1b.var |= ((1 << WGM13) | (1 << WGM12));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER1_clear_wavegenmode(void)
{
	dev()->tc1->tccr1a.var &= ~((1 << WGM11) | (1 << WGM10));
	dev()->tc1->tccr1b.var &= ~((1 << WGM13) | (1 << WGM12));
}

void TIMER_COUNTER1_interrupt(uint8_t interrupt)
{
	switch(interrupt){
		case 0:
		break;
		case 1:
		dev()->tc1->timsk1.var |= (1 << TOIE1);
		break;
		case 2:
		dev()->tc1->timsk1.var |= (1 << OCIE1A);
		break;
		case 3:
		dev()->tc1->timsk1.var |= (1 << OCIE1B);
		break;
		case 4:
		dev()->tc1->timsk1.var |= (1 << OCIE1C);
		break;
		case 5:
		dev()->tc1->timsk1.var |= (1 << ICIE1);
		break;
		default:
		break;
	}
	dev()->cpu->sreg.par.i = 1;
}
void TIMER_COUNTER1_clear_interrupt(void)
{
	dev()->tc1->timsk1.var &= ~((1 << ICIE1) | (1 << OCIE1C) | (1 << OCIE1B) | (1 << OCIE1A) | (1 << TOIE1));
	dev()->tc1->tifr1.var = (1 << ICF1) | (1 << OCF1C) | (1 << OCF1B) | (1 << OCF1A) | (1 << TOV1);
}

uint8_t TIMER_COUNTER1_start(uint16_t prescaler)
{
	if(!timer1_state){
		dev()->tc1->tccr1b.var &= ~(7 << CS10); /* stop timer */
		switch(prescaler){
			case 1:    dev()->tc1->tccr1b.var |= (1 << CS10); break;
			case 8:    dev()->tc1->tccr1b.var |= (2 << CS10); break;
			case 64:   dev()->tc1->tccr1b.var |= (3 << CS10); break;
			case 256:  dev()->tc1->tccr1b.var |= (4 << CS10); break;
			case 1024: dev()->tc1->tccr1b.var |= (5 << CS10); break;
			case 6:    dev()->tc1->tccr1b.var |= (6 << CS10); break; /* ext clock falling */
			case 7:    dev()->tc1->tccr1b.var |= (7 << CS10); break; /* ext clock rising */
			default:   dev()->tc1->tccr1b.var |= (5 << CS10); break;
		}
		timer1_state = 85;
	}
	return timer1_state;
}

void TIMER_COUNTER1_compoutmodeA(uint8_t compoutmode)
{
	dev()->tc1->tccr1a.var &= ~(3 << COM1A0);
	switch(compoutmode){
		case 0:
		break;
		case 1:
		dev()->portb->ddr.var |= 0x20; /* PB5 OC1A */
		dev()->tc1->tccr1a.var |= (1 << COM1A0);
		break;
		case 2:
		dev()->portb->ddr.var |= 0x20;
		dev()->tc1->tccr1a.var |= (1 << COM1A1);
		break;
		case 3:
		dev()->portb->ddr.var |= 0x20;
		dev()->tc1->tccr1a.var |= ((1 << COM1A0) | (1 << COM1A1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER1_compoutmodeB(uint8_t compoutmode)
{
	dev()->tc1->tccr1a.var &= ~(3 << COM1B0);
	switch(compoutmode){
		case 0:
		break;
		case 1:
		dev()->portb->ddr.var |= 0x40; /* PB6 OC1B */
		dev()->tc1->tccr1a.var |= (1 << COM1B0);
		break;
		case 2:
		dev()->portb->ddr.var |= 0x40;
		dev()->tc1->tccr1a.var |= (1 << COM1B1);
		break;
		case 3:
		dev()->portb->ddr.var |= 0x40;
		dev()->tc1->tccr1a.var |= ((1 << COM1B0) | (1 << COM1B1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER1_compoutmodeC(uint8_t compoutmode)
{
	dev()->tc1->tccr1a.var &= ~(3 << COM1C0);
	switch(compoutmode){
		case 0:
		break;
		case 1:
		dev()->portb->ddr.var |= 0x80; /* PB7 OC1C */
		dev()->tc1->tccr1a.var |= (1 << COM1C0);
		break;
		case 2:
		dev()->portb->ddr.var |= 0x80;
		dev()->tc1->tccr1a.var |= (1 << COM1C1);
		break;
		case 3:
		dev()->portb->ddr.var |= 0x80;
		dev()->tc1->tccr1a.var |= ((1 << COM1C0) | (1 << COM1C1));
		break;
		default:
		break;
	}
}
void TIMER_COUNTER1_clear_compoutmode(void)
{
	dev()->tc1->tccr1a.var &= ~(3 << COM1A0);
	dev()->tc1->tccr1a.var &= ~(3 << COM1B0);
	dev()->tc1->tccr1a.var &= ~(3 << COM1C0);
}

void TIMER_COUNTER1_compareA(uint16_t compare)
{
	dev()->tc1->ocr1a.var = compare;
}
void TIMER_COUNTER1_compareB(uint16_t compare)
{
	dev()->tc1->ocr1b.var = compare;
}
void TIMER_COUNTER1_compareC(uint16_t compare)
{
	dev()->tc1->ocr1c.var = compare;
}
void TIMER_COUNTER1_icr(uint16_t top)
{
	dev()->tc1->icr1.var = top;
}

uint8_t TIMER_COUNTER1_stop(void)
{
	dev()->tc1->tccr1b.var &= ~(7 << CS10); /* No clock source (stop) */
	timer1_state = 0;
	return timer1_state;
}
/*** Interrupts (AVR-GCC ISR names kept identical) ***/
ISR(TIMER1_CAPT_vect)
{
	if(atmega32u4_tc1_setup.callback.capt_vect){ atmega32u4_tc1_setup.callback.capt_vect(); }
}
ISR(TIMER1_COMPA_vect)
{
	if(atmega32u4_tc1_setup.callback.compa_vect){ atmega32u4_tc1_setup.callback.compa_vect(); }
}
ISR(TIMER1_COMPB_vect)
{
	if(atmega32u4_tc1_setup.callback.compb_vect){ atmega32u4_tc1_setup.callback.compb_vect(); }
}
ISR(TIMER1_COMPC_vect)
{
	if(atmega32u4_tc1_setup.callback.compc_vect){ atmega32u4_tc1_setup.callback.compc_vect(); }
}
ISR(TIMER1_OVF_vect)
{
	if(atmega32u4_tc1_setup.callback.ovf_vect){ atmega32u4_tc1_setup.callback.ovf_vect(); }
}
/*** EOF ***/

