/* ============================================================================
 * MagixOS - PIT Timer Driver
 * ============================================================================ */

#include <kernel/timer.h>
#include <kernel/irq.h>
#include <kernel/idt.h>

static volatile uint32_t timer_ticks = 0;
static volatile uint32_t timer_ms = 0;

void timer_init(uint32_t frequency)
{
    uint32_t divisor = PIT_FREQ / frequency;

    /* Send command byte */
    outb(PIT_CMD, 0x36);  /* Channel 0, lobyte/hibyte, rate generator */

    /* Send divisor */
    outb(PIT_CH0, divisor & 0xFF);
    outb(PIT_CH0, (divisor >> 8) & 0xFF);

    /* Install IRQ handler */
    irq_install_handler(0, timer_handler);
}

void timer_handler(registers_t* regs)
{
    timer_ticks++;
    timer_ms += 1000 / 100;  /* Assuming 100 Hz */

    /* Yield to scheduler every tick */
    schedule(regs);
}

uint32_t timer_get_ticks(void)
{
    return timer_ticks;
}

void timer_sleep(uint32_t ms)
{
    uint32_t target = timer_ticks + (ms * 100 / 1000);
    while (timer_ticks < target) {
        __asm__ volatile("hlt");
    }
}
