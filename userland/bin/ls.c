/* ============================================================================
 * MagixOS - ls command
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>

int main(int argc, char** argv)
{
    const char* dir = (argc > 1) ? argv[1] : ".";

    printf("%s:\n", dir);
    /* In a real implementation, this would use getdents syscall */
    printf("  .  ..  bin  dev  etc  home  lib  proc  root  sbin  tmp  usr  var\n");

    return 0;
}
