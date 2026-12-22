/**********************************************************************
ATMEGA32U4_TIMER4
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
**********************************************************************/

/*** Library ***/
#include "atmega32u4_timer4.h"

/*** Procedure declarations ***/
void TIMER_COUNTER4_wavegenmode(uint8_t mode);
void TIMER_COUNTER4_clear_wavegenmode(void);
void TIMER_COUNTER4_interrupt(uint8_t interrupt);
void TIMER_COUNTER4_clear_interrupt(void);
void TIMER_COUNTER4_compoutmodeA(uint8_t mode);
void TIMER_COUNTER4_compoutmodeB(uint8_t mode);
void TIMER_COUNTER4_compoutmodeD(uint8_t mode);
void TIMER_COUNTER4_clear_compoutmode(void);
void TIMER_COUNTER4_compareA(uint16_t compare);
void TIMER_COUNTER4_compareB(uint16_t compare);
void TIMER_COUNTER4_compareC(uint16_t compare);
void TIMER_COUNTER4_compareD(uint16_t compare);
uint8_t TIMER_COUNTER4_start(uint16_t prescaler);
uint8_t TIMER_COUNTER4_stop(void);

/*** Internal State ***/
static TC4_Handler atmega32u4_tc4_setup = {
	// V-table
	.wavegenmode       = TIMER_COUNTER4_wavegenmode,
	.clear_wavegenmode = TIMER_COUNTER4_clear_wavegenmode,
	.interrupt         = TIMER_COUNTER4_interrupt,
	.clear_interrupt   = TIMER_COUNTER4_clear_interrupt,
	.compoutmodeA      = TIMER_COUNTER4_compoutmodeA,
	.compoutmodeB      = TIMER_COUNTER4_compoutmodeB,
	.compoutmodeD      = TIMER_COUNTER4_compoutmodeD,
	.clear_compoutmode = TIMER_COUNTER4_clear_compoutmode,
	.compareA          = TIMER_COUNTER4_compareA,
	.compareB          = TIMER_COUNTER4_compareB,
	.compareC          = TIMER_COUNTER4_compareC,
	.compareD          = TIMER_COUNTER4_compareD,
	.start             = TIMER_COUNTER4_start,
	.stop              = TIMER_COUNTER4_stop
};
uint8_t timer4_state;

/*** Helper: Sync PWM4A/B/D bits if compare outputs are already enabled ***/
static void TIMER_COUNTER4_sync_pwm_outputs(void)
{
	uint8_t is_pwm = (dev()->tc4->tccr4b.par.pwm4x || (dev()->tc4->tccr4d.par.wgm4 != 0)) ? 1 : 0;

	if(dev()->tc4->tccr4a.var & (3 << COM4A0)){
		if(is_pwm) dev()->tc4->tccr4a.var |= (1 << PWM4A);
		else       dev()->tc4->tccr4a.var &= ~(1 << PWM4A);
	}
	if(dev()->tc4->tccr4a.var & (3 << COM4B0)){
		if(is_pwm) dev()->tc4->tccr4a.var |= (1 << PWM4B);
		else       dev()->tc4->tccr4a.var &= ~(1 << PWM4B);
	}
	if(dev()->tc4->tccr4c.var & (3 << COM4D0)){
		if(is_pwm) dev()->tc4->tccr4c.var |= (1 << PWM4D);
		else       dev()->tc4->tccr4c.var &= ~(1 << PWM4D);
	}
}

/*** Handler ***/
void tc4_enable(uint8_t wavegenmode, uint8_t interrupt)
{
	timer4_state = 0;

	// Power up Timer 4 (PRTIM4 is bit 4 of PRR1)
	dev()->cpu->prr1.var &= ~(1 << PRTIM4);

	TIMER_COUNTER4_clear_wavegenmode();
	TIMER_COUNTER4_clear_interrupt();
	TIMER_COUNTER4_clear_compoutmode();

	// Initialize 10-bit compare registers (0x03FF = 1023 max)
	TIMER_COUNTER4_compareA(0x03FF);
	TIMER_COUNTER4_compareB(0x03FF);
	TIMER_COUNTER4_compareC(0x03FF);
	TIMER_COUNTER4_compareD(0x03FF);

	TIMER_COUNTER4_wavegenmode(wavegenmode);
	TIMER_COUNTER4_interrupt(interrupt);
}

TC4_Handler* tc4(void){ return &atmega32u4_tc4_setup; }

/*** Waveform Generation ***/
void TIMER_COUNTER4_wavegenmode(uint8_t mode)
{
	TIMER_COUNTER4_clear_wavegenmode();
	switch(mode){
		// Fast PWM - OCR4C TOP
		case 0:
		dev()->tc4->tccr4b.par.pwm4x = 1;
		break;
		// Phase and Frequency Correct PWM - OCR4C TOP
		case 1:
		dev()->tc4->tccr4b.par.pwm4x = 1;
		dev()->tc4->tccr4d.var = (dev()->tc4->tccr4d.var & ~(1 << FPF4)) | (1 << WGM40);
		break;
		// PWM6 / Single-slope - OCR4C TOP
		case 2:
		dev()->tc4->tccr4b.par.pwm4x = 1;
		dev()->tc4->tccr4d.var = (dev()->tc4->tccr4d.var & ~(1 << FPF4)) | (1 << WGM41);
		break;
		// PWM6 / Dual-slope - OCR4C TOP
		case 3:
		dev()->tc4->tccr4b.par.pwm4x = 1;
		dev()->tc4->tccr4d.var = (dev()->tc4->tccr4d.var & ~(1 << FPF4)) | (1 << WGM41) | (1 << WGM40);
		break;
		// Normal - OCR4C Immediate TOP (non-PWM)
		case 4:
		dev()->tc4->tccr4b.par.pwm4x = 0;
		break;
		default:
		break;
	}
	TIMER_COUNTER4_sync_pwm_outputs();
}

void TIMER_COUNTER4_clear_wavegenmode(void)
{
	dev()->tc4->tccr4b.par.pwm4x = 0;
	dev()->tc4->tccr4d.var &= ~((1 << FPF4) | (1 << WGM41) | (1 << WGM40));
	TIMER_COUNTER4_sync_pwm_outputs();
}

/*** Interrupts ***/
void TIMER_COUNTER4_interrupt(uint8_t interrupt)
{
	switch(interrupt){
		case 0: break;
		case 1: dev()->tc4->timsk4.var |= (1 << TOIE4); break;
		case 2: dev()->tc4->timsk4.var |= (1 << OCIE4A); break;
		case 3: dev()->tc4->timsk4.var |= (1 << OCIE4B); break;
		case 4: dev()->tc4->timsk4.var |= (1 << OCIE4D); break;
		case 5: dev()->tc4->tccr4d.var = (dev()->tc4->tccr4d.var & ~(1 << FPF4)) | (1 << FPIE4); break;
		default: break;
	}
	dev()->cpu->sreg.var |= (1 << 7);
}

void TIMER_COUNTER4_clear_interrupt(void)
{
	dev()->tc4->timsk4.var &= ~((1 << OCIE4D) | (1 << OCIE4A) | (1 << OCIE4B) | (1 << TOIE4));
	dev()->tc4->tccr4d.var = (dev()->tc4->tccr4d.var & ~(1 << FPIE4)) | (1 << FPF4); // Disable FPIE4 & W1C FPF4
	dev()->tc4->tifr4.var = (1 << OCF4D) | (1 << OCF4A) | (1 << OCF4B) | (1 << TOV4);
}

/*** Compare Outputs ***/
void TIMER_COUNTER4_compoutmodeA(uint8_t mode)
{
	uint8_t pwm_en = (dev()->tc4->tccr4b.par.pwm4x || (dev()->tc4->tccr4d.par.wgm4 != 0)) ? (1 << PWM4A) : 0;
	dev()->tc4->tccr4a.var &= ~((3 << COM4A0) | (1 << PWM4A));
	switch(mode){
		case 0: break;
		case 1: dev()->portc->ddr.var |= (1 << 7); dev()->tc4->tccr4a.var |= (1 << COM4A0) | pwm_en; break; // PC7
		case 2: dev()->portc->ddr.var |= (1 << 7); dev()->tc4->tccr4a.var |= (1 << COM4A1) | pwm_en; break;
		case 3: dev()->portc->ddr.var |= (1 << 7); dev()->tc4->tccr4a.var |= ((1 << COM4A0) | (1 << COM4A1)) | pwm_en; break;
		default: break;
	}
}

void TIMER_COUNTER4_compoutmodeB(uint8_t mode)
{
	uint8_t pwm_en = (dev()->tc4->tccr4b.par.pwm4x || (dev()->tc4->tccr4d.par.wgm4 != 0)) ? (1 << PWM4B) : 0;
	dev()->tc4->tccr4a.var &= ~((3 << COM4B0) | (1 << PWM4B));
	switch(mode){
		case 0: break;
		case 1: dev()->portb->ddr.var |= (1 << 6); dev()->tc4->tccr4a.var |= (1 << COM4B0) | pwm_en; break; // PB6
		case 2: dev()->portb->ddr.var |= (1 << 6); dev()->tc4->tccr4a.var |= (1 << COM4B1) | pwm_en; break;
		case 3: dev()->portb->ddr.var |= (1 << 6); dev()->tc4->tccr4a.var |= ((1 << COM4B0) | (1 << COM4B1)) | pwm_en; break;
		default: break;
	}
}

void TIMER_COUNTER4_compoutmodeD(uint8_t mode)
{
	uint8_t pwm_en = (dev()->tc4->tccr4b.par.pwm4x || (dev()->tc4->tccr4d.par.wgm4 != 0)) ? (1 << PWM4D) : 0;
	dev()->tc4->tccr4c.var &= ~((3 << COM4D0) | (1 << PWM4D));
	switch(mode){
		case 0: break;
		case 1: dev()->portd->ddr.var |= (1 << 7); dev()->tc4->tccr4c.var |= (1 << COM4D0) | pwm_en; break; // PD7
		case 2: dev()->portd->ddr.var |= (1 << 7); dev()->tc4->tccr4c.var |= (1 << COM4D1) | pwm_en; break;
		case 3: dev()->portd->ddr.var |= (1 << 7); dev()->tc4->tccr4c.var |= ((1 << COM4D0) | (1 << COM4D1)) | pwm_en; break;
		default: break;
	}
}

void TIMER_COUNTER4_clear_compoutmode(void)
{
	dev()->tc4->tccr4a.var &= ~((3 << COM4A0) | (3 << COM4B0) | (1 << PWM4A) | (1 << PWM4B));
	dev()->tc4->tccr4c.var &= ~((3 << COM4D0) | (1 << PWM4D));
}

/*** Compare Registers (10-bit atomic TC4H + OCR4x writes) ***/
void TIMER_COUNTER4_compareA(uint16_t compare){
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc4->tc4h.var  = (uint8_t)((compare >> 8) & 0x03);
		dev()->tc4->ocr4a.var = (uint8_t)compare;
	}
}

void TIMER_COUNTER4_compareB(uint16_t compare){
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc4->tc4h.var  = (uint8_t)((compare >> 8) & 0x03);
		dev()->tc4->ocr4b.var = (uint8_t)compare;
	}
}

void TIMER_COUNTER4_compareC(uint16_t compare){
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc4->tc4h.var  = (uint8_t)((compare >> 8) & 0x03);
		dev()->tc4->ocr4c.var = (uint8_t)compare;
	}
}

void TIMER_COUNTER4_compareD(uint16_t compare){
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->tc4->tc4h.var  = (uint8_t)((compare >> 8) & 0x03);
		dev()->tc4->ocr4d.var = (uint8_t)compare;
	}
}

/*** Start / Stop (4-bit CS4[3:0] supports prescalers 1 to 16384) ***/
uint8_t TIMER_COUNTER4_start(uint16_t prescaler)
{
	if(!timer4_state){
		dev()->tc4->tccr4b.var &= ~(0x0F << CS40);
		switch(prescaler){
			case 1:     dev()->tc4->tccr4b.var |= (1  << CS40); break;
			case 2:     dev()->tc4->tccr4b.var |= (2  << CS40); break;
			case 4:     dev()->tc4->tccr4b.var |= (3  << CS40); break;
			case 8:     dev()->tc4->tccr4b.var |= (4  << CS40); break;
			case 16:    dev()->tc4->tccr4b.var |= (5  << CS40); break;
			case 32:    dev()->tc4->tccr4b.var |= (6  << CS40); break;
			case 64:    dev()->tc4->tccr4b.var |= (7  << CS40); break;
			case 128:   dev()->tc4->tccr4b.var |= (8  << CS40); break;
			case 256:   dev()->tc4->tccr4b.var |= (9  << CS40); break;
			case 512:   dev()->tc4->tccr4b.var |= (10 << CS40); break;
			case 1024:  dev()->tc4->tccr4b.var |= (11 << CS40); break;
			case 2048:  dev()->tc4->tccr4b.var |= (12 << CS40); break;
			case 4096:  dev()->tc4->tccr4b.var |= (13 << CS40); break;
			case 8192:  dev()->tc4->tccr4b.var |= (14 << CS40); break;
			case 16384: dev()->tc4->tccr4b.var |= (15 << CS40); break;
			default:    dev()->tc4->tccr4b.var |= (15 << CS40); break;
		}
		timer4_state = 85;
	}
	return timer4_state;
}

uint8_t TIMER_COUNTER4_stop(void)
{
	dev()->tc4->tccr4b.var &= ~(0x0F << CS40);
	timer4_state = 0;
	return timer4_state;
}

/*** EOF ***/

