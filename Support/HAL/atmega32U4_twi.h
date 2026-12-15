/**********************************************************************
    ATMEGA32U4_TWI
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
#ifndef _ATMEGA32U4_TWI_H_
#define _ATMEGA32U4_TWI_H_

/*** Library ***/
#include "mega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega16U4__) && !defined(__AVR_ATmega32U4__)
	#error "Not ATmega32U4"
#endif

#ifndef TWI_SCL_CLOCK
	#define TWI_SCL_CLOCK 100000UL
#endif

#define TWI_NACK  0
#define TWI_ACK   1
#define TWI_WRITE 0
#define TWI_READ  1

/*** Callback ***/
typedef struct {
    void (*twi_vect)(uint8_t status);
} TWI_Callback;

/*** Handler ***/
typedef struct {
    TWI_Callback callback;

    /*** V-Table ***/
    void (*enable)(uint8_t device_id, uint8_t prescaler);
    void (*start)(void);
    void (*connect)(uint8_t address, uint8_t rw);
    void (*master_write)(uint8_t data);
    uint8_t (*master_read)(uint8_t ack_nack);
    void (*stop)(void);
    uint8_t (*status)(void);
    void (*interrupt)(uint8_t enable);
    void (*disable)(void);
} TWI_Handler;

TWI_Handler* twi(void);

#endif
/*** EOF ***/

