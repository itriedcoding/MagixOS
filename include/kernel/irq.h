/* ============================================================================
 * MagixOS - Interrupt Requests (IRQ)
 * ============================================================================ */

#ifndef _KERNEL_IRQ_H
#define _KERNEL_IRQ_H

#include <kernel/types.h>
#include <kernel/gdt.h>

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1

void irq_init(void);
void irq_handler(registers_t* regs);
void irq_install_handler(uint8_t irq, void (*handler)(registers_t*));

#endif
