/* ============================================================================
 * MagixOS - Serial Port Driver (COM1)
 * ============================================================================ */

#ifndef _KERNEL_SERIAL_H
#define _KERNEL_SERIAL_H

#include <kernel/types.h>

#define SERIAL_COM1 0x3F8
#define SERIAL_COM2 0x2F8
#define SERIAL_COM3 0x3E8
#define SERIAL_COM4 0x2E8

void serial_init(uint16_t port);
void serial_putchar(uint16_t port, char c);
char serial_getchar(uint16_t port);
void serial_puts(uint16_t port, const char* str);
int  serial_received(uint16_t port);
int  serial_transmit_empty(uint16_t port);

#endif
