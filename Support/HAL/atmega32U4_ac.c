/**********************************************************************
    ATMEGA32U4_AC (Analog Comparator)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega32U4_ac.h"

/*** Procedure and Function declaration ***/
void AC_init(void);
void AC_enable(void);
void AC_disable(void);
void AC_bandgap(uint8_t enable);
void AC_neg_channel(uint8_t ch);
void AC_capture_enable(uint8_t enable);
void AC_digital_input(uint8_t disable);
void AC_interrupt(uint8_t enable, uint8_t mode);
void AC_clear_flag(void);
uint8_t AC_output(void);

/*** Internal State ***/
static AC_Handler atmega32u4_ac_setup = {
    // Callback
    .callback = {
        .comp_vect = NULL
    },
    // V-table
    .init           = AC_init,
    .enable         = AC_enable,
    .disable        = AC_disable,
    .bandgap        = AC_bandgap,
    .neg_channel    = AC_neg_channel,
    .capture_enable = AC_capture_enable,
    .digital_input  = AC_digital_input,
    .interrupt      = AC_interrupt,
    .clear_flag     = AC_clear_flag,
    .output         = AC_output
};

AC_Handler* ac(void){ return &atmega32u4_ac_setup; }

/*** Procedure and Function definition ***/
/* Note: ACSR read-modify-writes mask out ACI (W1C) so pending flags are preserved */
void AC_init(void)
{
    // Configure PE6 (AIN0) as floating input
    dev()->porte->ddr.var  &= ~(1 << 6);
    dev()->porte->port.var &= ~(1 << 6);

    // Disable digital input buffer on AIN0 to reduce power and noise
    dev()->ac->didr1.var |= (1 << AIN0D);

    // Enable Analog Comparator (ACD = 0), clear any pending ACI flag
    dev()->ac->acsr.var = (1 << ACI);
}

void AC_enable(void)
{
    // ACD = 0 enables the comparator
    dev()->ac->acsr.var &= ~((1 << ACI) | (1 << ACD));
}

void AC_disable(void)
{
    // ACD = 1 shuts down comparator power
    dev()->ac->acsr.var = (dev()->ac->acsr.var & ~(1 << ACI)) | (1 << ACD);
}

void AC_bandgap(uint8_t enable)
{
    if(enable){
        dev()->ac->acsr.var = (dev()->ac->acsr.var & ~(1 << ACI)) | (1 << ACBG);
    } else {
        dev()->ac->acsr.var &= ~((1 << ACI) | (1 << ACBG));
    }
}

void AC_neg_channel(uint8_t ch)
{
    // Routing an ADC channel to Comparator (-) requires ADEN = 0 and ACME = 1
    dev()->adc->adcsra.var &= ~((1 << ADIF) | (1 << ADEN));
    dev()->adc->adcsrb.par.acme = 1;

    switch(ch){
        case 0: case 1: case 4: case 5: case 6: case 7:
            dev()->adc->admux.par.mux0_4 = ch;
            dev()->adc->adcsrb.par.mux5  = 0;
            break;
        case 8: case 9: case 10: case 11: case 12: case 13:
            dev()->adc->admux.par.mux0_4 = (ch - 8);
            dev()->adc->adcsrb.par.mux5  = 1;
            break;
        default:
            break;
    }
}

void AC_capture_enable(uint8_t enable)
{
    if(enable){
        dev()->ac->acsr.var = (dev()->ac->acsr.var & ~(1 << ACI)) | (1 << ACIC);
    } else {
        dev()->ac->acsr.var &= ~((1 << ACI) | (1 << ACIC));
    }
}

void AC_digital_input(uint8_t disable)
{
    if(disable){
        dev()->ac->didr1.var |= (1 << AIN0D);
    } else {
        dev()->ac->didr1.var &= ~(1 << AIN0D);
    }
}

void AC_interrupt(uint8_t enable, uint8_t mode)
{
    // Always disable ACIE first before changing ACIS[1:0] (per datasheet recommendation)
    uint8_t reg = dev()->ac->acsr.var & ~((1 << ACI) | (1 << ACIE) | (0x03 << ACIS0));
    dev()->ac->acsr.var = reg;

    if(enable){
        reg |= ((mode & 0x03) << ACIS0) | (1 << ACIE) | (1 << ACI); // Clear stale flag & enable
        dev()->ac->acsr.var = reg;
        dev()->cpu->sreg.par.i = 1;
    }
}

void AC_clear_flag(void)
{
    dev()->ac->acsr.var |= (1 << ACI);
}

uint8_t AC_output(void)
{
    return (dev()->ac->acsr.var & (1 << ACO)) ? 1 : 0;
}

/*** Interrupts ***/
ISR(ANALOG_COMP_vect)
{
    if(atmega32u4_ac_setup.callback.comp_vect){ atmega32u4_ac_setup.callback.comp_vect(); }
}

/*** EOF ***/

