/**********************************************************************
    ATMEGA32U4_SPI
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     10/12/2026
**********************************************************************/
#ifndef _ATMEGA32U4_SPI_H_
#define _ATMEGA32U4_SPI_H_

/*** Library ***/
#include "mega32u4.h"

/*** Constant and Macro ***/
#if !defined(__AVR_ATmega32U4__)
	#error "Not ATmega32U4"
#endif

// Role
#define SPI_SLAVE       0
#define SPI_MASTER      1

// Data Order (DORD)
#define SPI_MSB_FIRST   0
#define SPI_LSB_FIRST   1

// SPI Modes (CPOL / CPHA)
#define SPI_MODE0       0  // CPOL = 0, CPHA = 0 (Sample Rising, Setup Falling)
#define SPI_MODE1       1  // CPOL = 0, CPHA = 1 (Setup Rising, Sample Falling)
#define SPI_MODE2       2  // CPOL = 1, CPHA = 0 (Sample Falling, Setup Rising)
#define SPI_MODE3       3  // CPOL = 1, CPHA = 1 (Setup Falling, Sample Rising)

// ATmega32U4 SPI Pins (Port B)
#define SPI_SS_PIN      0  // PB0
#define SPI_SCK_PIN     1  // PB1
#define SPI_MOSI_PIN    2  // PB2
#define SPI_MISO_PIN    3  // PB3

/*** Callback ***/
typedef struct {
    void (*stc_vect)(uint8_t rx_data);
} SPI_Callback;

/*** Handler ***/
typedef struct {
    SPI_Callback callback;

    /*** V-Table ***/
    void (*enable)(uint8_t role, uint8_t mode, uint8_t prescaler, uint8_t interrupt);
    void (*mode)(uint8_t mode);
    void (*data_order)(uint8_t order);
    void (*prescaler)(uint8_t div);
    void (*interrupt)(uint8_t enable);
    void (*ss_low)(void);
    void (*ss_high)(void);
    uint8_t (*transfer)(uint8_t data);
    void (*write)(uint8_t data);
    uint8_t (*read)(void);
    void (*transfer_buffer)(const uint8_t* tx_buf, uint8_t* rx_buf, uint16_t len);
    void (*disable)(void);
} SPI_Handler;

SPI_Handler* spi(void);

#endif
/*** EOF ***/

