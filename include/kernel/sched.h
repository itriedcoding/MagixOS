/* ============================================================================
 * MagixOS - Process Scheduler
 * ============================================================================ */

#ifndef _KERNEL_SCHED_H
#define _KERNEL_SCHED_H

#include <kernel/types.h>
#include <kernel/gdt.h>

#define PROCESS_MAX     64
#define PROCESS_STACK   4096
#define PROCESS_NAME_MAX 64

typedef enum {
    PROC_UNUSED,
    PROC_READY,
    PROC_RUNNING,
    PROC_SLEEPING,
    PROC_ZOMBIE,
    PROC_STOPPED
} process_state_t;

typedef struct process {
    pid_t pid;
    pid_t parent_pid;
    process_state_t state;
    char name[PROCESS_NAME_MAX];
    uint32_t esp;
    uint32_t ebp;
    uint32_t eip;
    uint32_t kernel_stack;
    page_directory_t* page_directory;
    int exit_code;
    int wait_flag;
    uint32_t sleep_ticks;
    struct process* next;
} process_t;

void scheduler_init(void);
void scheduler_run(void);
process_t* process_create(const char* name, void (*entry)(void));
process_t* process_fork(process_t* parent);
void process_exit(process_t* proc, int code);
void process_sleep(process_t* proc, uint32_t ticks);
void process_wake(process_t* proc);
process_t* process_get(pid_t pid);
process_t* process_get_current(void);
void process_yield(void);
void schedule(registers_t* regs);

#endif
