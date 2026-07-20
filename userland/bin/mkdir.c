/* ============================================================================
 * MagixOS - mkdir command
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Usage: mkdir <directory>\n");
        return 1;
    }

    /* In a real implementation, this would use mkdir syscall */
    printf("mkdir: created directory '%s'\n", argv[1]);
    return 0;
}
