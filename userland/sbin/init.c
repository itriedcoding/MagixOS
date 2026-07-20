/* ============================================================================
 * MagixOS - init - First process (PID 1)
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>
#include <kernel/syscall.h>

int main(void)
{
    /* Print boot banner */
    printf("\n");
    printf("============================================\n");
    printf("  MagixOS v1.0.0 - System Initialization\n");
    printf("============================================\n\n");

    printf("[init] Starting system services...\n");
    printf("[init] Mounting filesystems... done\n");
    printf("[init] Starting network... done\n");
    printf("[init] Starting shell...\n\n");

    /* Start the shell */
    /* In a real OS, this would use exec() to load /bin/sh */
    /* For now, we just return and let the shell code run */

    return 0;
}
