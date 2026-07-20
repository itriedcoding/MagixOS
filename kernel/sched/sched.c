/* ============================================================================
 * MagixOS - Process Scheduler
 * Round-robin preemptive scheduler
 * ============================================================================ */

#include <kernel/sched.h>
#include <kernel/mm.h>
#include <kernel/idt.h>
#include <kernel/timer.h>
#include <libc/string.h>

static process_t processes[PROCESS_MAX];
static process_t* current_process = NULL;
static process_t* process_list = NULL;
static int next_pid = 1;

void scheduler_init(void)
{
    memset(processes, 0, sizeof(processes));
    current_process = NULL;
    process_list = NULL;
}

process_t* process_create(const char* name, void (*entry)(void))
{
    /* Find free slot */
    int slot = -1;
    for (int i = 0; i < PROCESS_MAX; i++) {
        if (processes[i].state == PROC_UNUSED) {
            slot = i;
            break;
        }
    }
    if (slot == -1) return NULL;

    process_t* proc = &processes[slot];
    proc->pid = next_pid++;
    proc->parent_pid = 1;
    proc->state = PROC_READY;
    strncpy(proc->name, name, PROCESS_NAME_MAX - 1);

    /* Allocate kernel stack */
    proc->kernel_stack = (uint32_t)kmalloc(PROCESS_STACK);
    if (!proc->kernel_stack) return NULL;

    /* Set up stack frame */
    proc->esp = proc->kernel_stack + PROCESS_STACK - sizeof(registers_t);
    proc->ebp = proc->esp;
    proc->eip = (uint32_t)entry;

    /* Create page directory */
    proc->page_directory = (page_directory_t*)pmm_alloc_page();
    if (!proc->page_directory) return NULL;
    memset(proc->page_directory, 0, sizeof(page_directory_t));

    /* Link into process list */
    proc->next = process_list;
    process_list = proc;

    return proc;
}

process_t* process_get(pid_t pid)
{
    process_t* proc = process_list;
    while (proc) {
        if (proc->pid == pid) return proc;
        proc = proc->next;
    }
    return NULL;
}

process_t* process_get_current(void)
{
    return current_process;
}

void process_exit(process_t* proc, int code)
{
    if (!proc) return;
    proc->state = PROC_ZOMBIE;
    proc->exit_code = code;
}

void process_sleep(process_t* proc, uint32_t ticks)
{
    if (!proc) return;
    proc->state = PROC_SLEEPING;
    proc->sleep_ticks = timer_get_ticks() + ticks;
}

void process_wake(process_t* proc)
{
    if (!proc) return;
    proc->state = PROC_READY;
}

void process_yield(void)
{
    if (current_process) {
        current_process->state = PROC_READY;
    }
    /* Trigger reschedule via timer interrupt */
    outb(0x20, 0x20);
}

void schedule(registers_t* regs)
{
    /* Update current process context */
    if (current_process && current_process->state == PROC_RUNNING) {
        current_process->esp = regs->esp;
        current_process->ebp = regs->ebp;
        current_process->eip = regs->eip;
    }

    /* Wake sleeping processes */
    process_t* proc = process_list;
    while (proc) {
        if (proc->state == PROC_SLEEPING && timer_get_ticks() >= proc->sleep_ticks) {
            proc->state = PROC_READY;
        }
        proc = proc->next;
    }

    /* Find next ready process (round-robin) */
    process_t* next = NULL;
    if (current_process) {
        next = current_process->next;
        while (next) {
            if (next->state == PROC_READY) break;
            next = next->next;
        }
    }
    if (!next) {
        next = process_list;
        while (next) {
            if (next->state == PROC_READY) break;
            next = next->next;
        }
    }

    if (next && next != current_process) {
        /* Context switch */
        current_process = next;
        current_process->state = PROC_RUNNING;

        /* Update registers for return */
        regs->esp = current_process->esp;
        regs->ebp = current_process->ebp;
        regs->eip = current_process->eip;

        /* Switch page directory if needed */
        if (current_process->page_directory != vmm_get_directory()) {
            vmm_switch_directory(current_process->page_directory);
        }
    }
}

void scheduler_run(void)
{
    /* Create idle process */
    process_t* idle = process_create("idle", (void(*)(void))0);
    if (idle) {
        current_process = idle;
        idle->state = PROC_RUNNING;
    }

    /* Enable interrupts and let scheduler run */
    __asm__ volatile("sti");

    /* Infinite loop - scheduler runs via timer interrupts */
    for (;;) {
        __asm__ volatile("hlt");
    }
}
