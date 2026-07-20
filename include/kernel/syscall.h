/* ============================================================================
 * MagixOS - System Call Interface
 * ============================================================================ */

#ifndef _KERNEL_SYSCALL_H
#define _KERNEL_SYSCALL_H

#include <kernel/types.h>
#include <kernel/gdt.h>

#define SYSCALL_COUNT 128
#define SYSCALL_INTERRUPT 0x80

typedef int (*syscall_handler_t)(registers_t*);

void syscall_init(void);
void syscall_handler(registers_t* regs);

int syscall_exit(registers_t* regs);
int syscall_read(registers_t* regs);
int syscall_write(registers_t* regs);
int syscall_open(registers_t* regs);
int syscall_close(registers_t* regs);
int syscall_fork(registers_t* regs);
int syscall_exec(registers_t* regs);
int syscall_getpid(registers_t* regs);
int syscall_sbrk(registers_t* regs);
int syscall_wait(registers_t* regs);
int syscall_kill(registers_t* regs);
int syscall_reboot(registers_t* regs);

#endif
