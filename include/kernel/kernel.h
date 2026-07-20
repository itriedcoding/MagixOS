/* ============================================================================
 * MagixOS - Kernel Main Header
 * ============================================================================ */

#ifndef _KERNEL_KERNEL_H
#define _KERNEL_KERNEL_H

#include <kernel/types.h>

#define KERNEL_VERSION "1.0.0"
#define KERNEL_NAME    "MagixOS"

extern uint32_t __kernel_start;
extern uint32_t __kernel_end;

void kernel_main(uint32_t magic, uint32_t mboot_addr);
void kernel_panic(const char* fmt, ...);
void kprintf(const char* fmt, ...);
void kputs(const char* str);

#endif
