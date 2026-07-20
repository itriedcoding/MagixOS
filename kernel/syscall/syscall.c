/* ============================================================================
 * MagixOS - System Call Interface
 * ============================================================================ */

#include <kernel/syscall.h>
#include <kernel/sched.h>
#include <kernel/vfs.h>
#include <kernel/idt.h>
#include <kernel/timer.h>
#include <libc/string.h>

static syscall_handler_t syscall_handlers[SYSCALL_COUNT];

void syscall_init(void)
{
    memset(syscall_handlers, 0, sizeof(syscall_handlers));

    syscall_handlers[SYS_EXIT]   = syscall_exit;
    syscall_handlers[SYS_READ]   = syscall_read;
    syscall_handlers[SYS_WRITE]  = syscall_write;
    syscall_handlers[SYS_OPEN]   = syscall_open;
    syscall_handlers[SYS_CLOSE]  = syscall_close;
    syscall_handlers[SYS_FORK]   = syscall_fork;
    syscall_handlers[SYS_EXEC]   = syscall_exec;
    syscall_handlers[SYS_GETPID] = syscall_getpid;
    syscall_handlers[SYS_SBRK]   = syscall_sbrk;
    syscall_handlers[SYS_WAIT]   = syscall_wait;
    syscall_handlers[SYS_KILL]   = syscall_kill;
    syscall_handlers[SYS_REBOOT] = syscall_reboot;
}

void syscall_handler(registers_t* regs)
{
    uint32_t syscall_num = regs->eax;

    if (syscall_num < SYSCALL_COUNT && syscall_handlers[syscall_num]) {
        regs->eax = syscall_handlers[syscall_num](regs);
    } else {
        regs->eax = -1; /* Unknown syscall */
    }
}

int syscall_exit(registers_t* regs)
{
    process_t* proc = process_get_current();
    if (proc) {
        process_exit(proc, regs->ebx);
    }
    process_yield();
    return 0;
}

int syscall_read(registers_t* regs)
{
    return sys_read(regs->ebx, (void*)regs->ecx, regs->edx);
}

int syscall_write(registers_t* regs)
{
    return sys_write(regs->ebx, (const void*)regs->ecx, regs->edx);
}

int syscall_open(registers_t* regs)
{
    return sys_open((const char*)regs->ebx, regs->ecx);
}

int syscall_close(registers_t* regs)
{
    return sys_close(regs->ebx);
}

int syscall_fork(registers_t* regs)
{
    process_t* parent = process_get_current();
    if (!parent) return -1;

    process_t* child = process_fork(parent);
    if (!child) return -1;

    return child->pid;
}

int syscall_exec(registers_t* regs)
{
    /* Simple exec - just return for now */
    (void)regs;
    return -1;
}

int syscall_getpid(registers_t* regs)
{
    (void)regs;
    process_t* proc = process_get_current();
    return proc ? proc->pid : -1;
}

int syscall_sbrk(registers_t* regs)
{
    (void)regs;
    /* Simple sbrk - allocate memory */
    return (int)kmalloc(regs->ebx);
}

int syscall_wait(registers_t* regs)
{
    (void)regs;
    process_t* proc = process_get_current();
    if (proc) {
        proc->state = PROC_SLEEPING;
        process_yield();
    }
    return 0;
}

int syscall_kill(registers_t* regs)
{
    process_t* proc = process_get(regs->ebx);
    if (proc) {
        process_exit(proc, regs->ecx);
    }
    return 0;
}

int syscall_reboot(registers_t* regs)
{
    (void)regs;
    /* Reboot via keyboard controller */
    uint8_t good = 0x02;
    while (good & 0x02) {
        good = inb(0x64);
    }
    outb(0x64, 0xFE);
    __asm__ volatile("cli; hlt");
    return 0;
}
