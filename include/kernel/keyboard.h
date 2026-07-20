/* ============================================================================
 * MagixOS - Keyboard Driver
 * ============================================================================ */

#ifndef _KERNEL_KEYBOARD_H
#define _KERNEL_KEYBOARD_H

#include <kernel/types.h>

#define KB_DATA_PORT    0x60
#define KB_STATUS_PORT  0x64
#define KB_BUFFER_SIZE  256

typedef struct {
    uint8_t buffer[KB_BUFFER_SIZE];
    uint32_t head;
    uint32_t tail;
    uint32_t count;
} kb_buffer_t;

void keyboard_init(void);
char keyboard_getchar(void);
int  keyboard_has_data(void);
void keyboard_handler(registers_t* regs);

#endif
