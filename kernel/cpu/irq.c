/* ============================================================================
 * MagixOS - IRQ Implementation
 * ============================================================================ */

#include <kernel/irq.h>
#include <kernel/idt.h>
#include <kernel/gdt.h>

static void (*irq_handlers[16])(registers_t*);

void irq_init(void)
{
    /* Already remapped in idt_init() */
}

void irq_install_handler(uint8_t irq, void (*handler)(registers_t*))
{
    irq_handlers[irq] = handler;
}

void irq_handler(registers_t* regs)
{
    /* Send EOI (End of Interrupt) */
    if (regs->int_no >= 40) {
        outb(PIC2_CMD, 0x20);  /* Slave PIC */
    }
    outb(PIC1_CMD, 0x20);      /* Master PIC */

    /* Call handler */
    if (irq_handlers[regs->int_no - 32]) {
        irq_handlers[regs->int_no - 32](regs);
    }
}

/* Delay using port 0x80 */
void delay(uint32_t count)
{
    for (uint32_t i = 0; i < count; i++) {
        outb(0x80, 0);
    }
}
