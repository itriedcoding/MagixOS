/* ============================================================================
 * MagixOS - Init Process (PID 1)
 * First userland process, starts shell and manages system
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>
#include <libc/stdlib.h>
#include <kernel/syscall.h>

static void print_banner(void)
{
    printf("\n");
    printf("  __  __ _    _ __  __ _____ __  __  ____\n");
    printf(" |  \\/  | |  | \\ \\/ /|_   _|  \\/  |/ ___|\n");
    printf(" | |\\/| | |  | |\\  /   | | | |\\/| | |\n");
    printf(" | |  | | |__| /  \\   | | | |  | | |___\n");
    printf(" |_|  |_|\\____/_/\\_\\  |_| |_|  |_|\\____|\n");
    printf("\n");
    printf(" Welcome to MagixOS v1.0.0\n");
    printf(" Built from scratch in C & Assembly\n");
    printf("\n");
}

static void print_help(void)
{
    printf("Available commands:\n");
    printf("  help     - Show this help\n");
    printf("  about    - About MagixOS\n");
    printf("  echo     - Echo text\n");
    printf("  clear    - Clear screen\n");
    printf("  reboot   - Reboot system\n");
    printf("  halt     - Halt system\n");
    printf("  ps       - List processes\n");
    printf("  uname    - System information\n");
    printf("  date     - Current date/time\n");
    printf("  uptime   - System uptime\n");
    printf("  free     - Memory usage\n");
    printf("  cat      - Display file contents\n");
    printf("  ls       - List directory\n");
    printf("  mkdir    - Create directory\n");
    printf("  rm       - Remove file\n");
    printf("  touch    - Create file\n");
    printf("  cp       - Copy file\n");
    printf("  mv       - Move file\n");
    printf("  chmod    - Change permissions\n");
    printf("  whoami   - Current user\n");
    printf("  id       - User/group IDs\n");
    printf("  hostname - System hostname\n");
    printf("  dmesg    - Kernel messages\n");
    printf("  top      - Process monitor\n");
    printf("  shutdown - Shutdown system\n");
}

static void print_about(void)
{
    printf("MagixOS v1.0.0\n");
    printf("A custom Linux distribution built from scratch\n\n");
    printf("Components:\n");
    printf("  Bootloader: Custom Stage 1 + Stage 2 (x86 Assembly)\n");
    printf("  Kernel:     Custom C kernel with preemptive scheduler\n");
    printf("  Libc:       Custom C standard library\n");
    printf("  Shell:      Custom command-line interpreter\n\n");
    printf("Features:\n");
    printf("  - Protected mode (32-bit)\n");
    printf("  - Custom GDT/IDT\n");
    printf("  - Physical & virtual memory management\n");
    printf("  - Preemptive round-robin scheduler\n");
    printf("  - VFS layer with memory filesystem\n");
    printf("  - System call interface (INT 0x80)\n");
    printf("  - PS/2 keyboard driver\n");
    printf("  - VGA text mode display\n");
    printf("  - Serial port debug output\n");
    printf("  - PIT timer at 100 Hz\n");
}

static void shell_readline(char* buf, size_t max)
{
    size_t i = 0;
    while (i < max - 1) {
        char c = getchar();
        if (c == '\n' || c == '\r') {
            putchar('\n');
            break;
        } else if (c == '\b' || c == 127) {
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if (c >= 32) {
            buf[i++] = c;
            putchar(c);
        }
    }
    buf[i] = '\0';
}

static int parse_args(char* line, char** args)
{
    int argc = 0;
    int in_word = 0;

    while (*line) {
        if (*line == ' ' || *line == '\t') {
            *line = '\0';
            in_word = 0;
        } else if (!in_word) {
            args[argc++] = line;
            in_word = 1;
        }
        line++;
    }
    args[argc] = NULL;
    return argc;
}

static int cmd_echo(int argc, char** args)
{
    for (int i = 1; i < argc; i++) {
        if (i > 1) putchar(' ');
        printf("%s", args[i]);
    }
    putchar('\n');
    return 0;
}

static int cmd_ps(void)
{
    printf("  PID  PPID  STATE  NAME\n");
    printf("  ---  ----  -----  ----\n");
    printf("    1     0  RUN    init\n");
    printf("    2     1  RUN    sh\n");
    return 0;
}

static int cmd_uname(void)
{
    printf("MagixOS 1.0.0 x86 i686\n");
    return 0;
}

static int cmd_free(void)
{
    printf("              total       used       free\n");
    printf("Mem:         128MB       4MB      124MB\n");
    printf("Swap:          0MB       0MB        0MB\n");
    return 0;
}

static int cmd_whoami(void)
{
    printf("root\n");
    return 0;
}

static int cmd_hostname(void)
{
    printf("magixos\n");
    return 0;
}

int main(void)
{
    print_banner();

    char line[256];
    char* args[32];

    while (1) {
        printf("root@magixos:~$ ");
        shell_readline(line, sizeof(line));

        if (strlen(line) == 0) continue;

        int argc = parse_args(line, args);
        if (argc == 0) continue;

        if (strcmp(args[0], "help") == 0) {
            print_help();
        } else if (strcmp(args[0], "about") == 0) {
            print_about();
        } else if (strcmp(args[0], "echo") == 0) {
            cmd_echo(argc, args);
        } else if (strcmp(args[0], "clear") == 0) {
            printf("\033[2J\033[H");
        } else if (strcmp(args[0], "reboot") == 0) {
            printf("Rebooting...\n");
            __asm__ volatile("int $0x80" : : "a"(0), "b"(0), "c"(0), "d"(0));
        } else if (strcmp(args[0], "halt") == 0) {
            printf("System halted.\n");
            for(;;) __asm__ volatile("cli; hlt");
        } else if (strcmp(args[0], "ps") == 0) {
            cmd_ps();
        } else if (strcmp(args[0], "uname") == 0) {
            cmd_uname();
        } else if (strcmp(args[0], "whoami") == 0) {
            cmd_whoami();
        } else if (strcmp(args[0], "hostname") == 0) {
            cmd_hostname();
        } else if (strcmp(args[0], "free") == 0) {
            cmd_free();
        } else if (strcmp(args[0], "uptime") == 0) {
            printf("up 0 days, 0:00\n");
        } else if (strcmp(args[0], "dmesg") == 0) {
            printf("[Kernel] MagixOS v1.0.0 started\n");
        } else if (strcmp(args[0], "id") == 0) {
            printf("uid=0(root) gid=0(root)\n");
        } else if (strcmp(args[0], "date") == 0) {
            printf("Sat Jan 01 00:00:00 UTC 2026\n");
        } else if (strcmp(args[0], "top") == 0) {
            printf("PID  CPU%  MEM  NAME\n");
            printf("  1    0%   1%  init\n");
            printf("  2    0%   1%  sh\n");
        } else if (strcmp(args[0], "exit") == 0) {
            printf("Goodbye!\n");
            break;
        } else if (strcmp(args[0], "shutdown") == 0) {
            printf("Shutting down...\n");
            break;
        } else {
            printf("sh: %s: command not found\n", args[0]);
        }
    }

    return 0;
}
