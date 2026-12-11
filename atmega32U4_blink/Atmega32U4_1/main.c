/*************************************************************************
	MAIN
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega32U4
Date:     03122023
*************************************************************************/
#include "mega32u4.h"
#include "atmega32U4_timer1.h"
#include "atmega32U4_adc.h"

static volatile uint16_t target_ocr1a = 7812;

void toggle(void)
{
	dev()->portc->port.par.bit7 ^= 1;
	//tc1()->compareA(target_ocr1a);
}

int main(void)
{
	// 1. Disable Watchdog Timer in case the bootloader left it running
	dev()->cpu->mcusr.var = 0;
	wdt_disable();

	// 2. GPIO Setup: PC7 (LED) as output, Port F (ADC inputs) as high-Z inputs
	dev()->portc->ddr.par.bit7 = 1;
	dev()->portf->ddr.var = 0x00;
	dev()->portf->port.var = 0x00;

	// 3. ADC Setup: AVCC reference (1), Prescaler 128 (125 kHz @ 16 MHz), disable digital input on ADC0 (PF0)
	adc()->init(1, 128);
	adc()->digital_input((1 << 0));

	// 4. Timer 1 Setup: CTC Mode (4), OCIE1A Interrupt (2), Prescaler 1024
	tc1_enable(15, 2);
	tc1()->callback.compa_vect = toggle;
	tc1()->compareA(7812);
	tc1()->start(1024);

	while (1)
	{
		uint16_t val = adc()->read_channel(0);

		uint16_t next_ocr = 1500 + (val * 15);
		//ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
		//{
			tc1()->compareA(next_ocr);
		//}

		_delay_ms(50);
	}

	return 0;
}

