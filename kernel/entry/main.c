/* ============================================================================
 * MagixOS - Kernel Entry Point
 * Called from Stage 2 bootloader after jumping to protected mode
 * ============================================================================ */

#include <kernel/kernel.h>
#include <kernel/multiboot.h>
#include <kernel/gdt.h>
#include <kernel/idt.h>
#include <kernel/irq.h>
#include <kernel/vga.h>
#include <kernel/serial.h>
#include <kernel/keyboard.h>
#include <kernel/timer.h>
#include <kernel/mm.h>
#include <kernel/sched.h>
#include <kernel/vfs.h>
#include <kernel/syscall.h>
#include <libc/string.h>
#include <libc/stdio.h>

static multiboot_info_t* mboot_info = NULL;

/* Kernel entry point - called from assembly */
void kernel_main(uint32_t magic, uint32_t mboot_addr)
{
    /* Initialize VGA display */
    vga_init();
    vga_clear();

    /* Initialize serial port for debug output */
    serial_init(SERIAL_COM1);
    serial_puts(SERIAL_COM1, "\n[MagixOS] Kernel starting...\n");

    /* Verify multiboot */
    if (magic != MULTIBOOT_MAGIC) {
        kernel_panic("Invalid multiboot magic: 0x%08X", magic);
        return;
    }

    mboot_info = (multiboot_info_t*)mboot_addr;

    /* Display banner */
    kputs("");
    kputs("  __  __ _    _ __  __ _____ __  __  ____");
    kputs(" |  \\/  | |  | \\ \\/ /|_   _|  \\/  |/ ___|");
    kputs(" | |\\/| | |  | |\\  /   | | | |\\/| | |");
    kputs(" | |  | | |__| /  \\   | | | |  | | |___");
    kputs(" |_|  |_|\\____/_/\\_\\  |_| |_|  |_|\\____|");
    kputs("");
    kputs(" MagixOS v" KERNEL_VERSION " - Built from scratch in C & Assembly");
    kputs(" ====================================================");
    kputs("");

    /* Initialize subsystems */
    serial_puts(SERIAL_COM1, "[Kernel] Initializing GDT...\n");
    gdt_init();
    kputs("[OK] GDT initialized");

    serial_puts(SERIAL_COM1, "[Kernel] Initializing IDT...\n");
    idt_init();
    kputs("[OK] IDT initialized");

    serial_puts(SERIAL_COM1, "[Kernel] Initializing IRQ...\n");
    irq_init();
    kputs("[OK] IRQ initialized");

    /* Detect memory from multiboot */
    uint32_t mem_kb = 0;
    if (mboot_info->flags & MULTIBOOT_FLAG_MEM) {
        mem_kb = mboot_info->mem_upper + 1024;
    } else {
        mem_kb = 128 * 1024; /* Default 128MB */
    }

    serial_puts(SERIAL_COM1, "[Kernel] Initializing memory manager...\n");
    pmm_init(mem_kb * 1024);
    vmm_init();
    kputs("[OK] Memory manager initialized");

    char mem_str[64];
    sprintf(mem_str, "[OK] Detected %d MB RAM (%d KB)", mem_kb / 1024, mem_kb);
    kputs(mem_str);

    serial_puts(SERIAL_COM1, "[Kernel] Initializing timer...\n");
    timer_init(100);
    kputs("[OK] PIT timer at 100 Hz");

    serial_puts(SERIAL_COM1, "[Kernel] Initializing keyboard...\n");
    keyboard_init();
    kputs("[OK] Keyboard driver ready");

    serial_puts(SERIAL_COM1, "[Kernel] Initializing VFS...\n");
    vfs_init();
    kputs("[OK] VFS initialized");

    serial_puts(SERIAL_COM1, "[Kernel] Initializing syscalls...\n");
    syscall_init();
    kputs("[OK] System calls registered (INT 0x80)");

    serial_puts(SERIAL_COM1, "[Kernel] Initializing scheduler...\n");
    scheduler_init();
    kputs("[OK] Process scheduler ready");

    kputs("");
    kputs(" ====================================================");

    /* Display memory info */
    char info[128];
    sprintf(info, " Kernel: %s v%s", KERNEL_NAME, KERNEL_VERSION);
    kputs(info);
    sprintf(info, " Memory: %d MB", mem_kb / 1024);
    kputs(info);
    sprintf(info, " Kernel start: 0x%08X", (uint32_t)&__kernel_start);
    kputs(info);
    sprintf(info, " Kernel end:   0x%08X", (uint32_t)&__kernel_end);
    kputs(info);
    sprintf(info, " Free pages:   %d", pmm_get_free_count());
    kputs(info);
    kputs(" ====================================================");
    kputs("");

    serial_puts(SERIAL_COM1, "[Kernel] All systems initialized. Starting init...\n");

    /* Start init process */
    process_t* init = process_create("init", (void(*)(void))0);
    if (init) {
        kputs("[OK] Init process created (PID 1)");
    }

    /* Start the scheduler - this never returns */
    kputs("[Kernel] Entering scheduler...");
    kputs("");
    scheduler_run();

    /* Should never reach here */
    kernel_panic("Scheduler returned unexpectedly");
}

void kernel_panic(const char* fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);

    /* Red banner on VGA */
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    kputs("");
    kputs(" ====================================================");
    kputs("  KERNEL PANIC!");
    kputs(" ====================================================");
    kputs(buf);
    kputs("");
    kputs(" System halted.");

    serial_puts(SERIAL_COM1, "[PANIC] ");
    serial_puts(SERIAL_COM1, buf);
    serial_puts(SERIAL_COM1, "\n");

    /* Halt */
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

void kputs(const char* str)
{
    vga_puts(str);
    vga_putchar('\n');
    serial_puts(SERIAL_COM1, str);
    serial_putchar(SERIAL_COM1, '\n');
}

void kprintf(const char* fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    vga_puts(buf);
    serial_puts(SERIAL_COM1, buf);
}
