/* ============================================================================
 * MagixOS - touch command
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Usage: touch <file>\n");
        return 1;
    }

    FILE_t* fp = fopen(argv[1], "w");
    if (fp) {
        fclose(fp);
    } else {
        printf("touch: cannot create '%s'\n", argv[1]);
    }
    return 0;
}
