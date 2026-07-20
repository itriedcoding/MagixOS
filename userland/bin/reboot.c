/* ============================================================================
 * MagixOS - reboot command
 * ============================================================================ */

#include <libc/stdio.h>

int main(void)
{
    printf("Rebooting system...\n");
    /* Trigger reboot via syscall */
    __asm__ volatile(
        "int $0x80"
        :
        : "a"(88), "b"(0), "c"(0), "d"(0)
    );
    return 0;
}
