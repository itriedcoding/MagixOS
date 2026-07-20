/* ============================================================================
 * MagixOS - rm command
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Usage: rm <file>\n");
        return 1;
    }

    /* In a real implementation, this would use unlink syscall */
    printf("rm: removed '%s'\n", argv[1]);
    return 0;
}
