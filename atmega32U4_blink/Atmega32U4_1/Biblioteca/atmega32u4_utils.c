/********************************************************************
ATMEGA 32U4 UTILS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     22122026
*********************************************************************/
/*** File Library ***/
#include "atmega32u4.h"

// COMMON
uint16_t ReadHLByte(U_dbyte reg)
{
	uint8_t low = reg.par.l;
	uint8_t high = reg.par.h;
	return ((uint16_t)high << 8) | low;
}

uint16_t ReadLHByte(U_dbyte reg)
{
	uint8_t low = reg.par.l;
	uint8_t high = reg.par.h;
	return ((uint16_t)low << 8) | high;
}

U_dbyte WriteHLByte(uint16_t val) // AVR normal little endian
{
	U_dbyte reg;
	reg.par.h = (uint8_t)(val >> 8);
	reg.par.l = (uint8_t)val;
	return reg;
}

U_dbyte WriteLHByte(uint16_t val)
{
	U_dbyte reg;
	reg.par.l = (uint8_t)(val >> 8);
	reg.par.h = (uint8_t)val;
	return reg;
}

uint16_t SwapByte(uint16_t num)
{
	uint16_t tp = (num << 8);
	return (num >> 8) | tp;
}

uint8_t ByteMask(uint8_t target, uint8_t mask)
{
	return target & mask;
}

void ByteSet(uint8_t* target, uint8_t set)
{
	*target |= set;
}

void ByteClear(uint8_t* target, uint8_t clear)
{
	*target &= ~clear;
}

uint8_t ByteShiftright(uint8_t target, uint8_t shift)
{
	return target >> shift;
}

uint8_t ByteShiftleft(uint8_t target, uint8_t shift)
{
	return target << shift;
}

/******/
void ClockPrescalerSelect(uint8_t prescaler)
{
	dev_atmega32u4* device = dev();
	prescaler &= 0x0F;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		device->cpu->clkpr.var = (1 << CLKPCE);
		device->cpu->clkpr.var = prescaler;
	}
}

void MoveInterruptsToBoot(void)
{
	dev_atmega32u4* device = dev();
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		uint8_t temp = device->cpu->mcucr.var;
		/* Enable change of Interrupt Vectors */
		device->cpu->mcucr.var = temp | (1 << IVCE);
		/* Move interrupts to Boot Flash section */
		device->cpu->mcucr.var = (temp & ~(1 << IVCE)) | (1 << IVSEL);
	}
}

void MoveInterruptsToSram(void)
{
	dev_atmega32u4* device = dev();
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		uint8_t temp = device->cpu->mcucr.var;
		/* Enable change of Interrupt Vectors */
		device->cpu->mcucr.var = temp | (1 << IVCE);
		/* Move interrupts to Application Flash section */
		device->cpu->mcucr.var = temp & ~((1 << IVCE) | (1 << IVSEL));
	}
}

/***EOF***/

