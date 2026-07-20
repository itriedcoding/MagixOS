/* ============================================================================
 * MagixOS - Standard I/O Implementation
 * ============================================================================ */

#include <libc/stdio.h>
#include <libc/string.h>
#include <kernel/vfs.h>
#include <kernel/syscall.h>

static FILE_t _stdin  = { .fd = 0, .flags = O_RDONLY };
static FILE_t _stdout = { .fd = 1, .flags = O_WRONLY };
static FILE_t _stderr = { .fd = 2, .flags = O_WRONLY };

FILE_t* stdin  = &_stdin;
FILE_t* stdout = &_stdout;
FILE_t* stderr = &_stderr;

int printf(const char* fmt, ...)
{
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    int ret = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    puts(buf);
    return ret;
}

int puts(const char* s)
{
    __asm__ volatile(
        "int $0x80"
        :
        : "a"(SYS_WRITE), "b"(1), "c"(s), "d"(strlen(s))
    );
    char nl = '\n';
    __asm__ volatile(
        "int $0x80"
        :
        : "a"(SYS_WRITE), "b"(1), "c"(&nl), "d"(1)
    );
    return 0;
}

int putchar(int c)
{
    char ch = (char)c;
    __asm__ volatile(
        "int $0x80"
        :
        : "a"(SYS_WRITE), "b"(1), "c"(&ch), "d"(1)
    );
    return c;
}

int getchar(void)
{
    char c;
    __asm__ volatile(
        "int $0x80"
        : "=a"(c)
        : "a"(SYS_READ), "b"(0), "c"(&c), "d"(1)
    );
    return c;
}

FILE_t* fopen(const char* path, const char* mode)
{
    int flags = 0;
    if (mode[0] == 'r') flags = O_RDONLY;
    else if (mode[0] == 'w') flags = O_WRONLY | O_CREAT | O_TRUNC;
    else if (mode[0] == 'a') flags = O_WRONLY | O_CREAT | O_APPEND;

    FILE_t* fp = (FILE_t*)kmalloc(sizeof(FILE_t));
    if (!fp) return NULL;

    fp->fd = sys_open(path, flags);
    if (fp->fd < 0) {
        kfree(fp);
        return NULL;
    }
    fp->flags = flags;
    fp->eof = 0;
    fp->error = 0;
    fp->buf_pos = 0;
    fp->buf_len = 0;
    return fp;
}

int fclose(FILE_t* fp)
{
    if (!fp) return EOF;
    sys_close(fp->fd);
    kfree(fp);
    return 0;
}

size_t fread(void* ptr, size_t size, size_t nmemb, FILE_t* fp)
{
    size_t total = size * nmemb;
    int bytes = sys_read(fp->fd, ptr, total);
    return bytes / size;
}

size_t fwrite(const void* ptr, size_t size, size_t nmemb, FILE_t* fp)
{
    size_t total = size * nmemb;
    int bytes = sys_write(fp->fd, ptr, total);
    return bytes / size;
}

int sprintf(char* str, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int ret = vsnprintf(str, 0xFFFFFFFF, fmt, ap);
    va_end(ap);
    return ret;
}

int vsnprintf(char* str, size_t size, const char* fmt, va_list ap)
{
    char* start = str;
    char* end = str + size - 1;

    while (*fmt && str < end) {
        if (*fmt == '%') {
            fmt++;
            /* Handle format specifier */
            int pad_zero = 0;
            int pad_width = 0;

            /* Parse padding */
            if (*fmt == '0') { pad_zero = 1; fmt++; }
            while (*fmt >= '0' && *fmt <= '9') {
                pad_width = pad_width * 10 + (*fmt - '0');
                fmt++;
            }

            switch (*fmt) {
                case 'd':
                case 'i': {
                    int val = va_arg(ap, int);
                    char num[32];
                    itoa(val, num, 10);
                    int len = strlen(num);
                    while (pad_width-- > len && str < end) *str++ = pad_zero ? '0' : ' ';
                    strcpy(str, num);
                    str += strlen(num);
                    break;
                }
                case 'u': {
                    unsigned int val = va_arg(ap, unsigned int);
                    char num[32];
                    itoa(val, num, 10);
                    strcpy(str, num);
                    str += strlen(num);
                    break;
                }
                case 'x':
                case 'X': {
                    unsigned int val = va_arg(ap, unsigned int);
                    char num[32];
                    itoa(val, num, 16);
                    int len = strlen(num);
                    while (pad_width-- > len && str < end) *str++ = pad_zero ? '0' : ' ';
                    strcpy(str, num);
                    str += strlen(num);
                    break;
                }
                case 'p': {
                    unsigned long val = (unsigned long)va_arg(ap, void*);
                    char num[32];
                    *str++ = '0'; *str++ = 'x';
                    itoa(val, num, 16);
                    strcpy(str, num);
                    str += strlen(num);
                    break;
                }
                case 's': {
                    const char* s = va_arg(ap, const char*);
                    if (!s) s = "(null)";
                    strcpy(str, s);
                    str += strlen(s);
                    break;
                }
                case 'c': {
                    *str++ = (char)va_arg(ap, int);
                    break;
                }
                case '%': {
                    *str++ = '%';
                    break;
                }
                default:
                    *str++ = '%';
                    *str++ = *fmt;
                    break;
            }
        } else {
            *str++ = *fmt;
        }
        fmt++;
    }
    *str = '\0';
    return str - start;
}

int fprintf(FILE_t* fp, const char* fmt, ...)
{
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    int ret = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    sys_write(fp->fd, buf, strlen(buf));
    return ret;
}

int vprintf(const char* fmt, va_list ap)
{
    char buf[2048];
    int ret = vsnprintf(buf, sizeof(buf), fmt, ap);
    puts(buf);
    return ret;
}
