/* ============================================================================
 * MagixOS - shutdown command
 * ============================================================================ */

#include <libc/stdio.h>

int main(void)
{
    printf("System is going down for reboot NOW!\n");
    /* In a real OS, this would signal init to shut down */
    printf("System halted.\n");
    for(;;) __asm__ volatile("cli; hlt");
    return 0;
}
