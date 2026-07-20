/* ============================================================================
 * MagixOS - IDT (Interrupt Descriptor Table)
 * ============================================================================ */

#ifndef _KERNEL_IDT_H
#define _KERNEL_IDT_H

#include <kernel/types.h>
#include <kernel/gdt.h>

typedef struct {
    uint16_t base_low;
    uint16_t sel;
    uint8_t  always0;
    uint8_t  flags;
    uint16_t base_high;
} __attribute__((packed)) idt_entry_t;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) idt_ptr_t;

typedef void (*isr_handler_t)(registers_t*);

void idt_init(void);
void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);
void isr_install_handler(uint8_t isr, isr_handler_t handler);
void irq_install_handler(uint8_t irq, isr_handler_t handler);

#endif
