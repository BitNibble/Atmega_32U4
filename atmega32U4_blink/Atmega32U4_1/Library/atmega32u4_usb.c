/**********************************************************************
ATMEGA32U4_USB (Lightweight CDC-ACM Virtual Serial Port)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega32U4
Date:     21/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega32u4_usb.h"
#include <avr/pgmspace.h>

/*** Endpoint Configuration Constants ***/
#define EP_CONTROL      0
#define EP_CDC_INT      1
#define EP_CDC_OUT      2
#define EP_CDC_IN       3

#define EP0_SIZE        32
#define EP_INT_SIZE     8
#define EP_BULK_SIZE    64

#define USB_TX_TIMEOUT  10000U

/*** Standard & CDC USB Request Codes ***/
#define REQ_GET_STATUS          0x00
#define REQ_CLEAR_FEATURE       0x01
#define REQ_SET_ADDRESS         0x05
#define REQ_GET_DESCRIPTOR      0x06
#define REQ_GET_CONFIGURATION   0x08
#define REQ_SET_CONFIGURATION   0x09

#define DESC_DEVICE             0x01
#define DESC_CONFIGURATION      0x02
#define DESC_STRING             0x03

#define CDC_SET_LINE_CODING         0x20
#define CDC_GET_LINE_CODING         0x21
#define CDC_SET_CONTROL_LINE_STATE  0x22

/*** USB Descriptors in Flash (PROGMEM) ***/
static const uint8_t PROGMEM device_descriptor[18] = {
	18,                         // bLength
	DESC_DEVICE,                // bDescriptorType (Device)
	0x00, 0x02,                 // bcdUSB 2.00
	0x02,                       // bDeviceClass (CDC)
	0x00,                       // bDeviceSubClass
	0x00,                       // bDeviceProtocol
	EP0_SIZE,                   // bMaxPacketSize0 (32 bytes)
	(uint8_t)(USB_VID & 0xFF), (uint8_t)(USB_VID >> 8),
	(uint8_t)(USB_PID & 0xFF), (uint8_t)(USB_PID >> 8),
	0x00, 0x01,                 // bcdDevice 1.00
	1,                          // iManufacturer
	2,                          // iProduct
	0,                          // iSerialNumber
	1                           // bNumConfigurations
};

static const uint8_t PROGMEM config_descriptor[67] = {
	// Configuration Descriptor (9 bytes)
	9, DESC_CONFIGURATION, 67, 0,
	2,                          // bNumInterfaces (Control + Data)
	1,                          // bConfigurationValue
	0,                          // iConfiguration
	0x80,                       // bmAttributes (Bus powered)
	50,                         // bMaxPower (100 mA)

	// Interface 0: CDC Communication Class (9 bytes)
	9, 0x04, 0, 0, 1, 0x02, 0x02, 0x01, 0,

	// CDC Header Functional Descriptor (5 bytes)
	5, 0x24, 0x00, 0x10, 0x01,

	// CDC Call Management Functional Descriptor (5 bytes)
	5, 0x24, 0x01, 0x00, 1,

	// CDC ACM Functional Descriptor (4 bytes)
	4, 0x24, 0x02, 0x02,

	// CDC Union Functional Descriptor (5 bytes)
	5, 0x24, 0x06, 0, 1,

	// Endpoint 1: Interrupt IN (Notification, 7 bytes)
	7, 0x05, (0x80 | EP_CDC_INT), 0x03, EP_INT_SIZE, 0, 0xFF,

	// Interface 1: CDC Data Class (9 bytes)
	9, 0x04, 1, 0, 2, 0x0A, 0x00, 0x00, 0,

	// Endpoint 2: Bulk OUT (Host -> AVR, 7 bytes)
	7, 0x05, EP_CDC_OUT, 0x02, EP_BULK_SIZE, 0, 0,

	// Endpoint 3: Bulk IN (AVR -> Host, 7 bytes)
	7, 0x05, (0x80 | EP_CDC_IN), 0x02, EP_BULK_SIZE, 0, 0
};

static const uint8_t PROGMEM string_lang[4] = {
	4, DESC_STRING, 0x09, 0x04  // English (US)
};

static const uint8_t PROGMEM string_mfg[18] = {
	18, DESC_STRING,
	'A',0, 'T',0, 'm',0, 'e',0, 'g',0, 'a',0, '3',0, '2',0
};

static const uint8_t PROGMEM string_prod[24] = {
	24, DESC_STRING,
	'3',0, '2',0, 'U',0, '4',0, ' ',0, 'U',0, 'S',0, 'B',0, ' ',0, 'C',0, 'D',0
};

/*** File Variables ***/
static volatile uint8_t pending_address = 0;
static uint8_t line_coding[7] = { 0x00, 0xC2, 0x01, 0x00, 0x00, 0x00, 0x08 }; // 115200 8N1

static char usb_rx_buf[USB_RX_BUFFER_SIZE + 1];
static volatile uint8_t rx_head = 0;
static volatile uint8_t rx_tail = 0;

/*** Procedure and Function Declarations ***/
void USB_enable(void);
uint8_t USB_connected(void);
uint8_t USB_available(void);
char USB_read(void);
char* USB_gets(void);
void USB_rxflush(void);
void USB_write(uint8_t data);
void USB_putch(char c);
void USB_puts(const char* s);
void USB_write_buffer(const uint8_t* buf, uint16_t len);
void USB_disable(void);

static void USB_configure_endpoints(void);
static void USB_ep0_send_progmem(const uint8_t* data, uint16_t len, uint16_t req_len);
static void USB_ep0_handle_setup(void);
static void USB_GEN_ISR(void);
static void USB_COM_ISR(void);

/*** Internal State ***/
static USB_Handler atmega32u4_usb_setup = {
	.par = {
		.configured = 0,
		.dtr        = 0,
		.rts        = 0,
		.baudrate   = 115200UL
	},
	.enable       = USB_enable,
	.connected    = USB_connected,
	.available    = USB_available,
	.read         = USB_read,
	.gets         = USB_gets,
	.rxflush      = USB_rxflush,
	.write        = USB_write,
	.putch        = USB_putch,
	.puts         = USB_puts,
	.write_buffer = USB_write_buffer,
	.disable      = USB_disable
};

USB_Handler* usb(void){ return &atmega32u4_usb_setup; }

/*** Endpoint & ISR Helpers ***/
static void USB_configure_endpoints(void)
{
	// EP0: Control, 32-byte single bank
	dev()->usb->uenum.var   = EP_CONTROL;
	dev()->usb->ueconx.var  = (1 << EPEN);
	dev()->usb->uecfg0x.var = 0x00; // Control, OUT
	dev()->usb->uecfg1x.var = (2 << EPSIZE0) | (0 << EPBK0) | (1 << ALLOC);
	dev()->usb->ueienx.var  = (1 << RXSTPE);

	// EP1: Interrupt IN, 8-byte single bank
	dev()->usb->uenum.var   = EP_CDC_INT;
	dev()->usb->ueconx.var  = (1 << EPEN);
	dev()->usb->uecfg0x.var = (3 << EPTYPE0) | (1 << EPDIR);
	dev()->usb->uecfg1x.var = (0 << EPSIZE0) | (0 << EPBK0) | (1 << ALLOC);

	// EP2: Bulk OUT, 64-byte dual bank
	dev()->usb->uenum.var   = EP_CDC_OUT;
	dev()->usb->ueconx.var  = (1 << EPEN);
	dev()->usb->uecfg0x.var = (2 << EPTYPE0) | (0 << EPDIR);
	dev()->usb->uecfg1x.var = (3 << EPSIZE0) | (1 << EPBK0) | (1 << ALLOC);
	dev()->usb->ueienx.var  = (1 << RXOUTE);

	// EP3: Bulk IN, 64-byte dual bank
	dev()->usb->uenum.var   = EP_CDC_IN;
	dev()->usb->ueconx.var  = (1 << EPEN);
	dev()->usb->uecfg0x.var = (2 << EPTYPE0) | (1 << EPDIR);
	dev()->usb->uecfg1x.var = (3 << EPSIZE0) | (1 << EPBK0) | (1 << ALLOC);

	dev()->usb->uerst.var = 0x1E; // Reset EP1..EP4 FIFOs
	dev()->usb->uerst.var = 0x00;
}

static void USB_ep0_send_progmem(const uint8_t* data, uint16_t len, uint16_t req_len)
{
	if(len > req_len){
		len = req_len;
	}

	uint16_t sent = 0;
	while(sent < len){
		// Wait until IN bank ready or host aborts with OUT packet
		while(!(dev()->usb->ueintx.var & ((1 << TXINI) | (1 << RXOUTI)))){
			if(!(dev()->usb->ueconx.var & (1 << EPEN))) return;
		}
		if(dev()->usb->ueintx.var & (1 << RXOUTI)){
			dev()->usb->ueintx.var &= ~(1 << RXOUTI);
			return;
		}

		uint8_t chunk = (uint8_t)((len - sent) > EP0_SIZE ? EP0_SIZE : (len - sent));
		for(uint8_t i = 0; i < chunk; i++){
			dev()->usb->uedatx.var = pgm_read_byte(&data[sent + i]);
		}
		sent += chunk;
		dev()->usb->ueintx.var &= ~(1 << TXINI);
	}

	// Send ZLP if final packet was exactly EP0_SIZE
	if((len % EP0_SIZE) == 0 && len < req_len){
		while(!(dev()->usb->ueintx.var & (1 << TXINI)));
		dev()->usb->ueintx.var &= ~(1 << TXINI);
	}

	// Wait for status stage OUT ZLP from host
	while(!(dev()->usb->ueintx.var & (1 << RXOUTI)));
	dev()->usb->ueintx.var &= ~(1 << RXOUTI);
}

static void USB_ep0_handle_setup(void)
{
	dev()->usb->uenum.var = EP_CONTROL;

	uint8_t  bmRequestType = dev()->usb->uedatx.var;
	uint8_t  bRequest      = dev()->usb->uedatx.var;
	uint16_t wValue        = dev()->usb->uedatx.var;
	wValue                |= ((uint16_t)dev()->usb->uedatx.var << 8);
	uint16_t wIndex        = dev()->usb->uedatx.var;
	wIndex                |= ((uint16_t)dev()->usb->uedatx.var << 8);
	uint16_t wLength       = dev()->usb->uedatx.var;
	wLength               |= ((uint16_t)dev()->usb->uedatx.var << 8);

	(void)bmRequestType;
	(void)wIndex;

	// Acknowledge SETUP packet
	dev()->usb->ueintx.var &= ~((1 << RXSTPI) | (1 << RXOUTI) | (1 << TXINI));

	switch(bRequest){
		case REQ_GET_DESCRIPTOR: {
			uint8_t desc_type = (uint8_t)(wValue >> 8);
			uint8_t desc_idx  = (uint8_t)(wValue & 0xFF);
			if(desc_type == DESC_DEVICE){
				USB_ep0_send_progmem(device_descriptor, sizeof(device_descriptor), wLength);
				} else if(desc_type == DESC_CONFIGURATION){
				USB_ep0_send_progmem(config_descriptor, sizeof(config_descriptor), wLength);
				} else if(desc_type == DESC_STRING){
				if(desc_idx == 0)      USB_ep0_send_progmem(string_lang, sizeof(string_lang), wLength);
				else if(desc_idx == 1) USB_ep0_send_progmem(string_mfg, sizeof(string_mfg), wLength);
				else if(desc_idx == 2) USB_ep0_send_progmem(string_prod, sizeof(string_prod), wLength);
				else dev()->usb->ueconx.var |= (1 << STALLRQ);
				} else {
				dev()->usb->ueconx.var |= (1 << STALLRQ);
			}
			break;
		}
		case REQ_SET_ADDRESS:
		pending_address = (uint8_t)(wValue & 0x7F);
		dev()->usb->ueintx.var &= ~(1 << TXINI);
		while(!(dev()->usb->ueintx.var & (1 << TXINI)));
		dev()->usb->udaddr.var = pending_address | (1 << ADDEN);
		break;

		case REQ_SET_CONFIGURATION:
		atmega32u4_usb_setup.par.configured = (uint8_t)(wValue & 0xFF);
		dev()->usb->ueintx.var &= ~(1 << TXINI);
		USB_configure_endpoints();
		break;

		case REQ_GET_CONFIGURATION:
		dev()->usb->uedatx.var = atmega32u4_usb_setup.par.configured;
		dev()->usb->ueintx.var &= ~(1 << TXINI);
		while(!(dev()->usb->ueintx.var & (1 << RXOUTI)));
		dev()->usb->ueintx.var &= ~(1 << RXOUTI);
		break;

		case REQ_GET_STATUS:
		dev()->usb->uedatx.var = 0x00;
		dev()->usb->uedatx.var = 0x00;
		dev()->usb->ueintx.var &= ~(1 << TXINI);
		while(!(dev()->usb->ueintx.var & (1 << RXOUTI)));
		dev()->usb->ueintx.var &= ~(1 << RXOUTI);
		break;

		case CDC_SET_LINE_CODING:
		while(!(dev()->usb->ueintx.var & (1 << RXOUTI)));
		for(uint8_t i = 0; i < 7; i++){
			line_coding[i] = dev()->usb->uedatx.var;
		}
		atmega32u4_usb_setup.par.baudrate =
		((uint32_t)line_coding[0]) |
		((uint32_t)line_coding[1] << 8) |
		((uint32_t)line_coding[2] << 16) |
		((uint32_t)line_coding[3] << 24);
		dev()->usb->ueintx.var &= ~(1 << RXOUTI);
		dev()->usb->ueintx.var &= ~(1 << TXINI);
		break;
		case CDC_GET_LINE_CODING:
		for(uint8_t i = 0; i < 7; i++){
			dev()->usb->uedatx.var = line_coding[i];
		}
		dev()->usb->ueintx.var &= ~(1 << TXINI);
		while(!(dev()->usb->ueintx.var & (1 << RXOUTI)));
		dev()->usb->ueintx.var &= ~(1 << RXOUTI);
		break;
		case CDC_SET_CONTROL_LINE_STATE:
		atmega32u4_usb_setup.par.dtr = (wValue & 0x01) ? 1 : 0;
		atmega32u4_usb_setup.par.rts = (wValue & 0x02) ? 1 : 0;
		dev()->usb->ueintx.var &= ~(1 << TXINI);
		break;
		default:
		dev()->usb->ueconx.var |= (1 << STALLRQ);
		break;
	}
}
static void USB_GEN_ISR(void)
{
	uint8_t udint_flags = dev()->usb->udint.var;
	dev()->usb->udint.var = 0x00;
	if(udint_flags & (1 << EORSTI)){
		atmega32u4_usb_setup.par.configured = 0;
		atmega32u4_usb_setup.par.dtr        = 0;
		atmega32u4_usb_setup.par.rts        = 0;
		USB_configure_endpoints();
	}
}
static void USB_COM_ISR(void)
{
	uint8_t ep_mask = dev()->usb->ueint.var;
	// EP0 Control Setup
	if(ep_mask & (1 << EP_CONTROL)){
		dev()->usb->uenum.var = EP_CONTROL;
		if(dev()->usb->ueintx.var & (1 << RXSTPI)){
			USB_ep0_handle_setup();
		}
	}
	// EP2 Bulk OUT (Incoming Serial Bytes)
	if(ep_mask & (1 << EP_CDC_OUT)){
		dev()->usb->uenum.var = EP_CDC_OUT;
		if(dev()->usb->ueintx.var & (1 << RXOUTI)){
			while(dev()->usb->uebclx.var > 0){
				char c = (char)dev()->usb->uedatx.var;
				uint8_t next = (uint8_t)((rx_head + 1) % USB_RX_BUFFER_SIZE);
				if(next != rx_tail){
					usb_rx_buf[rx_head] = c;
					rx_head = next;
				}
			}
			// Release bank back to USB hardware
			dev()->usb->ueintx.var &= ~((1 << RXOUTI) | (1 << FIFOCON));
		}
	}
}
/*** Public API ***/
void USB_enable(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		// Power up USB peripheral (PRUSB = bit 7 of PRR1)
		dev()->cpu->prr1.var &= ~(1 << PRUSB);
		// Enable 3.3V USB pad regulator
		dev()->usb->uhwcon.var |= (1 << UVREGE);
		// Configure 48 MHz PLL (PINDIV = 1 for 16 MHz XTAL, 0 for 8 MHz XTAL)
		#if (F_CPU == 16000000UL)
		PLLCSR = (1 << PINDIV) | (1 << PLLE);
		#else
		PLLCSR = (1 << PLLE);
		#endif
		while(!(PLLCSR & (1 << PLOCK)));
		// Enable USB controller & unfreeze clock
		dev()->usb->usbcon.var = (1 << USBE) | (1 << OTGPADE);
		dev()->usb->usbcon.var &= ~(1 << FRZCLK);
		// Full-speed mode (LSM = 0) & attach D+ pull-up (DETACH = 0)
		dev()->usb->udcon.var = 0x00;
		rx_head = 0;
		rx_tail = 0;
		atmega32u4_usb_setup.par.configured = 0;
		// Hook into central IRQ layer
		irq()->usb->gen = USB_GEN_ISR;
		irq()->usb->com = USB_COM_ISR;
		// Enable End-Of-Reset interrupt
		dev()->usb->udien.var = (1 << EORSTE);
	}
	dev()->cpu->sreg.par.i = 1;
}
uint8_t USB_connected(void)
{
	return (atmega32u4_usb_setup.par.configured && atmega32u4_usb_setup.par.dtr) ? 1 : 0;
}
uint8_t USB_available(void)
{
	uint8_t count;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		count = (uint8_t)((USB_RX_BUFFER_SIZE + rx_head - rx_tail) % USB_RX_BUFFER_SIZE);
	}
	return count;
}
char USB_read(void)
{
	char c = 0;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		if(rx_head != rx_tail){
			c = usb_rx_buf[rx_tail];
			rx_tail = (uint8_t)((rx_tail + 1) % USB_RX_BUFFER_SIZE);
		}
	}
	return c;
}
char* USB_gets(void)
{
	static char line_buf[USB_RX_BUFFER_SIZE + 1];
	uint8_t i = 0;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		while(rx_head != rx_tail && i < USB_RX_BUFFER_SIZE){
			line_buf[i++] = usb_rx_buf[rx_tail];
			rx_tail = (uint8_t)((rx_tail + 1) % USB_RX_BUFFER_SIZE);
		}
		line_buf[i] = '\0';
	}
	return line_buf;
}
void USB_rxflush(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		rx_head = 0;
		rx_tail = 0;
	}
}
void USB_write_buffer(const uint8_t* buf, uint16_t len)
{
	if(!atmega32u4_usb_setup.par.configured || !buf || len == 0){
		return;
	}
	uint16_t sent = 0;
	while(sent < len){
		uint8_t prev_sreg = SREG;
		cli();
		dev()->usb->uenum.var = EP_CDC_IN;
		uint16_t timeout = 0;
		while(!(dev()->usb->ueintx.var & (1 << RWAL))){
			SREG = prev_sreg;
			if(!atmega32u4_usb_setup.par.configured || ++timeout > USB_TX_TIMEOUT){
				return;
			}
			prev_sreg = SREG;
			cli();
			dev()->usb->uenum.var = EP_CDC_IN;
		}
		uint8_t chunk = (uint8_t)((len - sent) > EP_BULK_SIZE ? EP_BULK_SIZE : (len - sent));
		for(uint8_t i = 0; i < chunk; i++){
			dev()->usb->uedatx.var = buf[sent + i];
		}
		sent += chunk;
		// Commit IN bank to host
		dev()->usb->ueintx.var &= ~((1 << TXINI) | (1 << FIFOCON));
		SREG = prev_sreg;
	}
	// Send Zero-Length Packet if total payload was an exact multiple of 64 bytes
	if((len % EP_BULK_SIZE) == 0){
		uint8_t prev_sreg = SREG;
		cli();
		dev()->usb->uenum.var = EP_CDC_IN;
		uint16_t timeout = 0;
		while(!(dev()->usb->ueintx.var & (1 << RWAL))){
			SREG = prev_sreg;
			if(++timeout > USB_TX_TIMEOUT) return;
			prev_sreg = SREG;
			cli();
			dev()->usb->uenum.var = EP_CDC_IN;
		}
		dev()->usb->ueintx.var &= ~((1 << TXINI) | (1 << FIFOCON));
		SREG = prev_sreg;
	}
}
void USB_write(uint8_t data)
{
	USB_write_buffer(&data, 1);
}
void USB_putch(char c)
{
	USB_write((uint8_t)c);
}
void USB_puts(const char* s)
{
	if(!s) return;
	uint16_t len = 0;
	while(s[len] != '\0'){
		len++;
	}
	USB_write_buffer((const uint8_t*)s, len);
}
void USB_disable(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->usb->udcon.var  = (1 << DETACH);
		dev()->usb->usbcon.var = (1 << FRZCLK);
		PLLCSR = 0x00;
		dev()->usb->uhwcon.var &= ~(1 << UVREGE);
		irq()->usb->gen = NULL;
		irq()->usb->com = NULL;
		atmega32u4_usb_setup.par.configured = 0;
		atmega32u4_usb_setup.par.dtr        = 0;
		atmega32u4_usb_setup.par.rts        = 0;
		dev()->cpu->prr1.var |= (1 << PRUSB);
	}
}

/*** EOF ***/

