/******************************************************************************
	atmega32u4_irq.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: ATmega32U4
*******************************************************************************/
#include "atmega32u4_irq.h"
#include <avr/interrupt.h>

/*-------------------------------------------------------------
    EXTERNAL INTERRUPTS
-------------------------------------------------------------*/

static irq_exti_t exti =
{
    .int0 = NULL,
    .int1 = NULL,
    .int2 = NULL,
    .int3 = NULL,
    .int6 = NULL
};

void __attribute__((weak)) int0_callback(void) {}
void __attribute__((weak)) int1_callback(void) {}
void __attribute__((weak)) int2_callback(void) {}
void __attribute__((weak)) int3_callback(void) {}
void __attribute__((weak)) int6_callback(void) {}

ISR(INT0_vect)
{
    if (irq()->exti->int0 != NULL)
        irq()->exti->int0();
    else
        int0_callback();
}

ISR(INT1_vect)
{
    if (irq()->exti->int1 != NULL)
        irq()->exti->int1();
    else
        int1_callback();
}

ISR(INT2_vect)
{
    if (irq()->exti->int2 != NULL)
        irq()->exti->int2();
    else
        int2_callback();
}

ISR(INT3_vect)
{
    if (irq()->exti->int3 != NULL)
        irq()->exti->int3();
    else
        int3_callback();
}

ISR(INT6_vect)
{
    if (irq()->exti->int6 != NULL)
        irq()->exti->int6();
    else
        int6_callback();
}

/*-------------------------------------------------------------
    PIN CHANGE INTERRUPTS
-------------------------------------------------------------*/

static irq_pcint_t pcint =
{
    .pcint0 = NULL
};

void __attribute__((weak)) pcint0_callback(void) {}

ISR(PCINT0_vect)
{
    if (irq()->pcint->pcint0 != NULL)
        irq()->pcint->pcint0();
    else
        pcint0_callback();
}

/*-------------------------------------------------------------
    TIMERS
-------------------------------------------------------------*/

static irq_tim8_event_t  timer0 = {0};
static irq_tim16_event_t timer1 = {0};
static irq_tim16_event_t timer3 = {0};
static irq_tim10_event_t timer4 = {0};

static irq_tim_t tim =
{
    .timer0 = &timer0,
    .timer1 = &timer1,
    .timer3 = &timer3,
    .timer4 = &timer4
};

/* TIMER0 */
void __attribute__((weak)) timer0_compa_callback(void) {}
void __attribute__((weak)) timer0_compb_callback(void) {}
void __attribute__((weak)) timer0_ovf_callback(void)   {}

ISR(TIMER0_COMPA_vect)
{
    if (irq()->timer->timer0->compa != NULL)
        irq()->timer->timer0->compa();
    else
        timer0_compa_callback();
}

ISR(TIMER0_COMPB_vect)
{
    if (irq()->timer->timer0->compb != NULL)
        irq()->timer->timer0->compb();
    else
        timer0_compb_callback();
}

ISR(TIMER0_OVF_vect)
{
    if (irq()->timer->timer0->ovf != NULL)
        irq()->timer->timer0->ovf();
    else
        timer0_ovf_callback();
}

/* TIMER1 */
void __attribute__((weak)) timer1_capt_callback(void)  {}
void __attribute__((weak)) timer1_compa_callback(void) {}
void __attribute__((weak)) timer1_compb_callback(void) {}
void __attribute__((weak)) timer1_compc_callback(void) {}
void __attribute__((weak)) timer1_ovf_callback(void)   {}

ISR(TIMER1_CAPT_vect)
{
    if (irq()->timer->timer1->capt != NULL)
        irq()->timer->timer1->capt();
    else
        timer1_capt_callback();
}

ISR(TIMER1_COMPA_vect)
{
    if (irq()->timer->timer1->compa != NULL)
        irq()->timer->timer1->compa();
    else
        timer1_compa_callback();
}

ISR(TIMER1_COMPB_vect)
{
    if (irq()->timer->timer1->compb != NULL)
        irq()->timer->timer1->compb();
    else
        timer1_compb_callback();
}

ISR(TIMER1_COMPC_vect)
{
    if (irq()->timer->timer1->compc != NULL)
        irq()->timer->timer1->compc();
    else
        timer1_compc_callback();
}

ISR(TIMER1_OVF_vect)
{
    if (irq()->timer->timer1->ovf != NULL)
        irq()->timer->timer1->ovf();
    else
        timer1_ovf_callback();
}

/* TIMER3 */
void __attribute__((weak)) timer3_capt_callback(void)  {}
void __attribute__((weak)) timer3_compa_callback(void) {}
void __attribute__((weak)) timer3_compb_callback(void) {}
void __attribute__((weak)) timer3_compc_callback(void) {}
void __attribute__((weak)) timer3_ovf_callback(void)   {}

ISR(TIMER3_CAPT_vect)
{
    if (irq()->timer->timer3->capt != NULL)
        irq()->timer->timer3->capt();
    else
        timer3_capt_callback();
}

ISR(TIMER3_COMPA_vect)
{
    if (irq()->timer->timer3->compa != NULL)
        irq()->timer->timer3->compa();
    else
        timer3_compa_callback();
}

ISR(TIMER3_COMPB_vect)
{
    if (irq()->timer->timer3->compb != NULL)
        irq()->timer->timer3->compb();
    else
        timer3_compb_callback();
}

ISR(TIMER3_COMPC_vect)
{
    if (irq()->timer->timer3->compc != NULL)
        irq()->timer->timer3->compc();
    else
        timer3_compc_callback();
}

ISR(TIMER3_OVF_vect)
{
    if (irq()->timer->timer3->ovf != NULL)
        irq()->timer->timer3->ovf();
    else
        timer3_ovf_callback();
}

/* TIMER4 */
void __attribute__((weak)) timer4_compa_callback(void) {}
void __attribute__((weak)) timer4_compb_callback(void) {}
void __attribute__((weak)) timer4_compd_callback(void) {}
void __attribute__((weak)) timer4_ovf_callback(void)   {}
void __attribute__((weak)) timer4_fpf_callback(void)   {}

ISR(TIMER4_COMPA_vect)
{
    if (irq()->timer->timer4->compa != NULL)
        irq()->timer->timer4->compa();
    else
        timer4_compa_callback();
}

ISR(TIMER4_COMPB_vect)
{
    if (irq()->timer->timer4->compb != NULL)
        irq()->timer->timer4->compb();
    else
        timer4_compb_callback();
}

ISR(TIMER4_COMPD_vect)
{
    if (irq()->timer->timer4->compd != NULL)
        irq()->timer->timer4->compd();
    else
        timer4_compd_callback();
}

ISR(TIMER4_OVF_vect)
{
    if (irq()->timer->timer4->ovf != NULL)
        irq()->timer->timer4->ovf();
    else
        timer4_ovf_callback();
}

ISR(TIMER4_FPF_vect)
{
    if (irq()->timer->timer4->fpf != NULL)
        irq()->timer->timer4->fpf();
    else
        timer4_fpf_callback();
}

/*-------------------------------------------------------------
    USART (USART1)
-------------------------------------------------------------*/

static irq_usart_event_t usart1 = {0};

static irq_uart_t uart =
{
    .usart1 = &usart1
};

/* USART1 */
void __attribute__((weak)) usart1_rxc_callback(void)  {}
void __attribute__((weak)) usart1_udre_callback(void) {}
void __attribute__((weak)) usart1_txc_callback(void)  {}

ISR(USART1_RX_vect)
{
    if (irq()->uart->usart1->rxc != NULL)
        irq()->uart->usart1->rxc();
    else
        usart1_rxc_callback();
}

ISR(USART1_UDRE_vect)
{
    if (irq()->uart->usart1->udre != NULL)
        irq()->uart->usart1->udre();
    else
        usart1_udre_callback();
}

ISR(USART1_TX_vect)
{
    if (irq()->uart->usart1->txc != NULL)
        irq()->uart->usart1->txc();
    else
        usart1_txc_callback();
}

/*-------------------------------------------------------------
    SPI
-------------------------------------------------------------*/

static irq_spi_t spi =
{
    .stc = NULL
};

void __attribute__((weak)) spi_stc_callback(void) {}

ISR(SPI_STC_vect)
{
    if (irq()->spi->stc != NULL)
        irq()->spi->stc();
    else
        spi_stc_callback();
}

/*-------------------------------------------------------------
    TWI (I2C)
-------------------------------------------------------------*/

static irq_twi_t twi =
{
    .twi = NULL
};

void __attribute__((weak)) twi_callback(void) {}

ISR(TWI_vect)
{
    if (irq()->twi->twi != NULL)
        irq()->twi->twi();
    else
        twi_callback();
}

/*-------------------------------------------------------------
    ADC & ANALOG COMPARATOR
-------------------------------------------------------------*/

static irq_adc_t adc =
{
    .complete = NULL,
    .comp     = NULL
};

void __attribute__((weak)) adc_complete_callback(void) {}
void __attribute__((weak)) analog_comp_callback(void)  {}

ISR(ADC_vect)
{
    if (irq()->adc->complete != NULL)
        irq()->adc->complete();
    else
        adc_complete_callback();
}

ISR(ANALOG_COMP_vect)
{
    if (irq()->adc->comp != NULL)
        irq()->adc->comp();
    else
        analog_comp_callback();
}

/*-------------------------------------------------------------
    USB (GENERAL & ENDPOINT/PIPE)
-------------------------------------------------------------*/

static irq_usb_t usb =
{
    .gen = NULL,
    .com = NULL
};

void __attribute__((weak)) usb_gen_callback(void) {}
void __attribute__((weak)) usb_com_callback(void) {}

ISR(USB_GEN_vect)
{
    if (irq()->usb->gen != NULL)
        irq()->usb->gen();
    else
        usb_gen_callback();
}

ISR(USB_COM_vect)
{
    if (irq()->usb->com != NULL)
        irq()->usb->com();
    else
        usb_com_callback();
}

/*-------------------------------------------------------------
    SYSTEM (WDT, EEPROM, SPM)
-------------------------------------------------------------*/

static irq_sys_t sys =
{
    .wdt       = NULL,
    .ee_ready  = NULL,
    .spm_ready = NULL
};

void __attribute__((weak)) wdt_callback(void)       {}
void __attribute__((weak)) ee_ready_callback(void)  {}
void __attribute__((weak)) spm_ready_callback(void) {}

ISR(WDT_vect)
{
    if (irq()->sys->wdt != NULL)
        irq()->sys->wdt();
    else
        wdt_callback();
}

ISR(EE_READY_vect)
{
    if (irq()->sys->ee_ready != NULL)
        irq()->sys->ee_ready();
    else
        ee_ready_callback();
}

ISR(SPM_READY_vect)
{
    if (irq()->sys->spm_ready != NULL)
        irq()->sys->spm_ready();
    else
        spm_ready_callback();
}

/*-------------------------------------------------------------
    ROOT
-------------------------------------------------------------*/

static IRQ_Handle irq_root =
{
    &exti,
    &pcint,
    &tim,
    &uart,
    &spi,
    &twi,
    &adc,
    &usb,
    &sys
};

IRQ_Handle *irq(void)
{
    return &irq_root;
}

/*** EOF ***/

