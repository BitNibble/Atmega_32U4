/********************************************************************
ATMEGA 32U4 MAPPING
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     26092025
*********************************************************************/
/*** File Library ***/
#include "atmega32u4.h"

/*** Internal Function Prototypes ***/
void EnablePeripheral(uint16_t peripheral_base);
void DisablePeripheral(uint16_t peripheral_base);

/*** Internal State ***/
static dev_atmega32u4 atmega32u4_setup = {
	// GPWR
	.gpiar = (Atmega32U4_GPIAR*) Atmega32U4_GPIAR_Address,
	// AC
	.ac = (Atmega32U4_AnalogComparator*) Atmega32U4_AnalogComparator_Address,
	// ADC
	.adc = (Atmega32U4_AnalogToDigitalConverter*) Atmega32U4_AnalogToDigitalConverter_Address,
	// BOOT_LOAD
	.boot_load = (Atmega32U4_Bootloader*) Atmega32U4_Bootloader_Address,
	// CPU
	.cpu = (Atmega32U4_CPURegister*) Atmega32U4_CPURegister_Address,
	// EEPROM
	.eeprom = (Atmega32U4_Eeprom*) Atmega32U4_Eeprom_Address,
	// EXINT
	.exint = (Atmega32U4_ExternalInterrupt*) Atmega32U4_ExternalInterrupt_Address,
	// JTAG
	.jtag = (Atmega32U4_JtagInterface*) Atmega32U4_JtagInterface_Address,
	// PLL
	.pll = (Atmega32U4_PhaseLockedLoop*) Atmega32U4_PhaseLockedLoop_Address,
	// PORTB
	.portb = (Atmega32U4_PORTB*) Atmega32U4_PORTB_Address,
	// PORTC
	.portc = (Atmega32U4_PORTC*) Atmega32U4_PORTC_Address,
	// PORTD
	.portd = (Atmega32U4_PORTD*) Atmega32U4_PORTD_Address,
	// PORTE
	.porte = (Atmega32U4_PORTE*) Atmega32U4_PORTE_Address,
	// PORTF
	.portf = (Atmega32U4_PORTF*) Atmega32U4_PORTF_Address,
	// SPI
	.spi = (Atmega32U4_SerialPeripherialInterface*) Atmega32U4_SerialPeripherialInterface_Address,
	// TC0
	.tc0 = (Atmega32U4_TimerCounter0*) Atmega32U4_TimerCounter0_Address,
	// TC1
	.tc1 = (Atmega32U4_TimerCounter1*) Atmega32U4_TimerCounter1_Address,
	// TC3
	.tc3 = (Atmega32U4_TimerCounter3*) Atmega32U4_TimerCounter3_Address,
	// TC4
	.tc4 = (Atmega32U4_TimerCounter4*) Atmega32U4_TimerCounter4_Address,
	// TWI
	.twi = (Atmega32U4_TwoWireSerialInterface*) Atmega32U4_TwoWireSerialInterface_Address,
	// USART1
	.usart1 = (Atmega32U4_Usart1*) Atmega32U4_Usart1_Address,
	// USB_DEVICE
	.usb = (Atmega32U4_UsbDeviceRegister*) Atmega32U4_UsbDeviceRegister_Address,
	// WDT
	.wdt = (Atmega32U4_WatchdogTimer*) Atmega32U4_WatchdogTimer_Address,
	// Function
	.enable_peripheral = EnablePeripheral,
	.disable_peripheral = DisablePeripheral,
};

dev_atmega32u4* dev(void) { return (dev_atmega32u4*) &atmega32u4_setup; }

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
	prescaler &= 0x0F;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		atmega32u4_setup.cpu->clkpr.var = (1 << CLKPCE);
		atmega32u4_setup.cpu->clkpr.var = prescaler;
	}
}

void MoveInterruptsToBoot(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		uint8_t temp = atmega32u4_setup.cpu->mcucr.var;
		/* Enable change of Interrupt Vectors */
		atmega32u4_setup.cpu->mcucr.var = temp | (1 << IVCE);
		/* Move interrupts to Boot Flash section */
		atmega32u4_setup.cpu->mcucr.var = (temp & ~(1 << IVCE)) | (1 << IVSEL);
	}
}

void MoveInterruptsToSram(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		uint8_t temp = atmega32u4_setup.cpu->mcucr.var;
		/* Enable change of Interrupt Vectors */
		atmega32u4_setup.cpu->mcucr.var = temp | (1 << IVCE);
		/* Move interrupts to Application Flash section */
		atmega32u4_setup.cpu->mcucr.var = temp & ~((1 << IVCE) | (1 << IVSEL));
	}
}

// Function
void EnablePeripheral(uint16_t peripheral_base)
{
	switch(peripheral_base){
		case Atmega32U4_AnalogToDigitalConverter_Address:
		atmega32u4_setup.cpu->prr0.var &= ~(1 << PRADC);
		break;
		case Atmega32U4_SerialPeripherialInterface_Address:
		atmega32u4_setup.cpu->prr0.var &= ~(1 << PRSPI);
		break;
		case Atmega32U4_TimerCounter1_Address:
		atmega32u4_setup.cpu->prr0.var &= ~(1 << PRTIM1);
		break;
		case Atmega32U4_TimerCounter0_Address:
		atmega32u4_setup.cpu->prr0.var &= ~(1 << PRTIM0);
		break;
		case Atmega32U4_TwoWireSerialInterface_Address:
		atmega32u4_setup.cpu->prr0.var &= ~(1 << PRTWI);
		break;
		case Atmega32U4_Usart1_Address:
		atmega32u4_setup.cpu->prr1.var &= ~(1 << PRUSART1);
		break;
		case Atmega32U4_TimerCounter3_Address:
		atmega32u4_setup.cpu->prr1.var &= ~(1 << PRTIM3);
		break;
		case Atmega32U4_TimerCounter4_Address:
		atmega32u4_setup.cpu->prr1.var &= ~(1 << PRTIM4);
		break;
		case Atmega32U4_UsbDeviceRegister_Address:
		atmega32u4_setup.cpu->prr1.var &= ~(1 << PRUSB);
		break;
		default:
		break;
	}
}

void DisablePeripheral(uint16_t peripheral_base)
{
	switch(peripheral_base){
		case Atmega32U4_AnalogToDigitalConverter_Address:
		atmega32u4_setup.adc->adcsra.var &= ~(1 << ADEN); // Hardware requires ADEN=0 before PRADC=1
		atmega32u4_setup.cpu->prr0.var |= (1 << PRADC);
		break;
		case Atmega32U4_SerialPeripherialInterface_Address:
		atmega32u4_setup.cpu->prr0.var |= (1 << PRSPI);
		break;
		case Atmega32U4_TimerCounter1_Address:
		atmega32u4_setup.cpu->prr0.var |= (1 << PRTIM1);
		break;
		case Atmega32U4_TimerCounter0_Address:
		atmega32u4_setup.cpu->prr0.var |= (1 << PRTIM0);
		break;
		case Atmega32U4_TwoWireSerialInterface_Address:
		atmega32u4_setup.cpu->prr0.var |= (1 << PRTWI);
		break;
		case Atmega32U4_Usart1_Address:
		atmega32u4_setup.cpu->prr1.var |= (1 << PRUSART1);
		break;
		case Atmega32U4_TimerCounter3_Address:
		atmega32u4_setup.cpu->prr1.var |= (1 << PRTIM3);
		break;
		case Atmega32U4_TimerCounter4_Address:
		atmega32u4_setup.cpu->prr1.var |= (1 << PRTIM4);
		break;
		case Atmega32U4_UsbDeviceRegister_Address:
		atmega32u4_setup.cpu->prr1.var |= (1 << PRUSB);
		break;
		default:
		break;
	}
}

/***EOF***/

