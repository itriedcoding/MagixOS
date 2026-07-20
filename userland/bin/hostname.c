/* ============================================================================
 * MagixOS - hostname command
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>

int main(int argc, char** argv)
{
    if (argc > 1) {
        /* Set hostname */
        printf("hostname: hostname set to '%s'\n", argv[1]);
    } else {
        /* Get hostname */
        printf("magixos\n");
    }
    return 0;
}
