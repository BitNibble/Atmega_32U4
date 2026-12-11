/**********************************************************************
    ATMEGA32U4 NATIVE MICROCHIP STUDIO (STK500v2 / AVR068) BOOTLOADER
Author:   <sergio.salazar.santos@gmail.com>
Hardware: ATmega32U4 @ 16 MHz (USART1: PD2=RXD1, PD3=TXD1 @ 115200 baud)
Boot Size: 2048 Bytes (1024 Words) @ 0x7800 (HFUSE = 0xDA)
Linker:   -Wl,--section-start=.text=0x7800 -nostartfiles
**********************************************************************/
#ifndef __AVR_ATmega32U4__
    #define __AVR_ATmega32U4__
#endif
#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/boot.h>
#include <avr/pgmspace.h>
#include <avr/wdt.h>
#include <util/delay.h>

/* STK500v2 Framing Constants (AVR068) */
#define MESSAGE_START           0x1B
#define TOKEN                   0x0E

/* STK500v2 Commands */
#define CMD_SIGN_ON             0x01
#define CMD_SET_PARAMETER       0x02
#define CMD_GET_PARAMETER       0x03
#define CMD_LOAD_ADDRESS        0x06
#define CMD_ENTER_PROGMODE_ISP  0x10
#define CMD_LEAVE_PROGMODE_ISP  0x11
#define CMD_CHIP_ERASE_ISP      0x12
#define CMD_PROGRAM_FLASH_ISP   0x13
#define CMD_READ_FLASH_ISP      0x14
#define CMD_SPI_MULTI           0x1D

/* STK500v2 Status */
#define STATUS_CMD_OK           0x00

#define BOOT_START_ADDR         0x7800UL

static uint8_t msg_buf[160]; // SPM_PAGESIZE is 128 bytes on ATmega32U4

static void uart1_init(void)
{
    PRR1   &= ~(1 << PRUSART1); // Power up USART1
    UCSR1A  = (1 << U2X1);
    UBRR1H  = 0;
    UBRR1L  = 16; // 115200 baud @ 16 MHz
    UCSR1B  = (1 << RXEN1) | (1 << TXEN1);
    UCSR1C  = (1 << UCSZ11) | (1 << UCSZ10); // 8N1
}

static void uart1_putc(uint8_t c)
{
    while(!(UCSR1A & (1 << UDRE1)));
    UDR1 = c;
}

static uint8_t uart1_getc_timeout(uint8_t *out)
{
    uint32_t timeout = 800000UL; // ~2.0 second window on reset
    while(!(UCSR1A & (1 << RXC1))){
        if(--timeout == 0) return 0;
    }
    *out = UDR1;
    return 1;
}

static uint8_t uart1_getc(void)
{
    while(!(UCSR1A & (1 << RXC1)));
    return UDR1;
}

static void stk500v2_send(uint8_t seq, uint16_t len)
{
    uint8_t csum = MESSAGE_START ^ seq ^ (uint8_t)(len >> 8) ^ (uint8_t)len ^ TOKEN;
    uart1_putc(MESSAGE_START);
    uart1_putc(seq);
    uart1_putc((uint8_t)(len >> 8));
    uart1_putc((uint8_t)len);
    uart1_putc(TOKEN);

    for(uint16_t i = 0; i < len; i++){
        uart1_putc(msg_buf[i]);
        csum ^= msg_buf[i];
    }
    uart1_putc(csum);
}

static void app_start(void)
{
    UCSR1B = 0x00;
    UCSR1A = 0x00;
    boot_rww_enable();
    asm volatile("jmp 0x0000");
}

int main(void) __attribute__((naked, section(".init9")));
int main(void)
{
    uint8_t b, seq, csum;
    uint16_t len;
    uint32_t address = 0;

    asm volatile("clr __zero_reg__");
    SP = RAMEND;
    MCUSR = 0;
    wdt_disable();

    // Blink PC7 once to show bootloader is active
    DDRC  |= (1 << PC7);
    PORTC |= (1 << PC7);
    _delay_ms(50);
    PORTC &= ~(1 << PC7);

    uart1_init();

    // Wait ~2 seconds for Microchip Studio STK500 packet; otherwise jump to app
    if(!uart1_getc_timeout(&b) || b != MESSAGE_START){
        if(pgm_read_word(0x0000) != 0xFFFF){
            app_start();
        }
    }

    for(;;){
        if(b != MESSAGE_START){
            b = uart1_getc();
            continue;
        }

        seq  = uart1_getc();
        len  = ((uint16_t)uart1_getc() << 8);
        len |= uart1_getc();
        if(uart1_getc() != TOKEN || len > sizeof(msg_buf)){
            b = uart1_getc();
            continue;
        }

        csum = MESSAGE_START ^ seq ^ (uint8_t)(len >> 8) ^ (uint8_t)len ^ TOKEN;
        for(uint16_t i = 0; i < len; i++){
            msg_buf[i] = uart1_getc();
            csum ^= msg_buf[i];
        }
        if(uart1_getc() != csum){
            b = uart1_getc();
            continue;
        }

        uint8_t cmd = msg_buf[0];

        switch(cmd){
            case CMD_SIGN_ON:
            {
                const char sig[] = "STK500_2";
                msg_buf[0] = CMD_SIGN_ON;
                msg_buf[1] = STATUS_CMD_OK;
                msg_buf[2] = 8;
                for(uint8_t i = 0; i < 8; i++) msg_buf[3 + i] = sig[i];
                stk500v2_send(seq, 11);
                break;
            }

            case CMD_SET_PARAMETER:
                msg_buf[0] = CMD_SET_PARAMETER;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_GET_PARAMETER:
            {
                uint8_t param = msg_buf[1];
                msg_buf[0] = CMD_GET_PARAMETER;
                msg_buf[1] = STATUS_CMD_OK;
                if(param == 0x90)      msg_buf[2] = 0x02;
                else if(param == 0x91) msg_buf[2] = 0x02;
                else if(param == 0x92) msg_buf[2] = 0x0A;
                else if(param == 0x94) msg_buf[2] = 50;
                else                   msg_buf[2] = 0x00;
                stk500v2_send(seq, 3);
                break;
            }

            case CMD_ENTER_PROGMODE_ISP:
                msg_buf[0] = CMD_ENTER_PROGMODE_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_LEAVE_PROGMODE_ISP:
                msg_buf[0] = CMD_LEAVE_PROGMODE_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                _delay_ms(10);
                app_start();
                break;

            case CMD_CHIP_ERASE_ISP:
                for(uint32_t addr = 0; addr < BOOT_START_ADDR; addr += SPM_PAGESIZE){
                    boot_page_erase(addr);
                    boot_spm_busy_wait();
                }
                boot_rww_enable();
                msg_buf[0] = CMD_CHIP_ERASE_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_LOAD_ADDRESS:
                address  = ((uint32_t)(msg_buf[1] & 0x7F) << 24);
                address |= ((uint32_t)msg_buf[2] << 16);
                address |= ((uint32_t)msg_buf[3] << 8);
                address |= (uint32_t)msg_buf[4];
                address <<= 1;
                msg_buf[0] = CMD_LOAD_ADDRESS;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_PROGRAM_FLASH_ISP:
            {
                uint16_t num_bytes = ((uint16_t)msg_buf[1] << 8) | msg_buf[2];
                if(address < BOOT_START_ADDR){
                    boot_page_erase(address);
                    boot_spm_busy_wait();

                    for(uint16_t i = 0; i < num_bytes; i += 2){
                        uint16_t w = msg_buf[10 + i] | ((uint16_t)msg_buf[10 + i + 1] << 8);
                        boot_page_fill(address + i, w);
                    }

                    boot_page_write(address);
                    boot_spm_busy_wait();
                    boot_rww_enable();
                }
                address += num_bytes;
                msg_buf[0] = CMD_PROGRAM_FLASH_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;
            }

            case CMD_READ_FLASH_ISP:
            {
                uint16_t num_bytes = ((uint16_t)msg_buf[1] << 8) | msg_buf[2];
                msg_buf[0] = CMD_READ_FLASH_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                for(uint16_t i = 0; i < num_bytes; i++){
                    msg_buf[2 + i] = pgm_read_byte((uint16_t)(address + i));
                }
                msg_buf[2 + num_bytes] = STATUS_CMD_OK;
                address += num_bytes;
                stk500v2_send(seq, num_bytes + 3);
                break;
            }

            case CMD_SPI_MULTI:
            {
                uint8_t num_rx = msg_buf[2];
                uint8_t spi_cmd = msg_buf[4];
                uint8_t sig_idx = msg_buf[6];
                uint8_t resp = 0x00;

                if(spi_cmd == 0x30){
                    if(sig_idx == 0)      resp = 0x1E; // Atmel
                    else if(sig_idx == 1) resp = 0x95; // ATmega32U4
                    else if(sig_idx == 2) resp = 0x87;
                }

                msg_buf[0] = CMD_SPI_MULTI;
                msg_buf[1] = STATUS_CMD_OK;
                for(uint8_t i = 0; i < num_rx; i++) msg_buf[2 + i] = 0x00;
                if(num_rx >= 4) msg_buf[5] = resp;
                msg_buf[2 + num_rx] = STATUS_CMD_OK;
                stk500v2_send(seq, num_rx + 3);
                break;
            }

            default:
                msg_buf[0] = cmd;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;
        }

        b = uart1_getc();
    }
}

