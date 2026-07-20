/* ============================================================================
 * MagixOS - Standard I/O (libc)
 * ============================================================================ */

#ifndef _LIBC_STDIO_H
#define _LIBC_STDIO_H

#include <kernel/types.h>

#define EOF (-1)
#define BUFSIZ 1024

typedef struct {
    int fd;
    int flags;
    int eof;
    int error;
    size_t buf_pos;
    size_t buf_len;
    char buf[BUFSIZ];
} FILE_t;

extern FILE_t* stdin;
extern FILE_t* stdout;
extern FILE_t* stderr;

FILE_t* fopen(const char* path, const char* mode);
int fclose(FILE_t* fp);
size_t fread(void* ptr, size_t size, size_t nmemb, FILE_t* fp);
size_t fwrite(const void* ptr, size_t size, size_t nmemb, FILE_t* fp);
int fseek(FILE_t* fp, long offset, int whence);
long ftell(FILE_t* fp);
int fgetc(FILE_t* fp);
char* fgets(char* str, int n, FILE_t* fp);
int fputc(int c, FILE_t* fp);
int fputs(const char* s, FILE_t* fp);
int fprintf(FILE_t* fp, const char* fmt, ...);
int printf(const char* fmt, ...);
int sprintf(char* str, const char* fmt, ...);
int snprintf(char* str, size_t size, const char* fmt, ...);
int sscanf(const char* str, const char* fmt, ...);
int vprintf(const char* fmt, va_list ap);
int vsprintf(char* str, const char* fmt, va_list ap);
int vsnprintf(char* str, size_t size, const char* fmt, va_list ap);

int getchar(void);
int putchar(int c);
int puts(const char* s);
int gets(char* s);

void perror(const char* s);

#endif
