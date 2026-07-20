/* ============================================================================
 * MagixOS - Timer Driver (PIT - Programmable Interval Timer)
 * ============================================================================ */

#ifndef _KERNEL_TIMER_H
#define _KERNEL_TIMER_H

#include <kernel/types.h>

#define PIT_FREQ 1193182
#define PIT_CH0  0x40
#define PIT_CH1  0x41
#define PIT_CH2  0x42
#define PIT_CMD  0x43

void timer_init(uint32_t frequency);
void timer_handler(registers_t* regs);
uint32_t timer_get_ticks(void);
void timer_sleep(uint32_t ms);

#endif
