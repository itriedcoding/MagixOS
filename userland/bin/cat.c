/* ============================================================================
 * MagixOS - cat command
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Usage: cat <file>\n");
        return 1;
    }

    FILE_t* fp = fopen(argv[1], "r");
    if (!fp) {
        printf("cat: %s: No such file or directory\n", argv[1]);
        return 1;
    }

    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        fwrite(buf, 1, n, stdout);
    }

    fclose(fp);
    return 0;
}
