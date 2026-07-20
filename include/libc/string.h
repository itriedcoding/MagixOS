/* ============================================================================
 * MagixOS - String Library (libc)
 * ============================================================================ */

#ifndef _LIBC_STRING_H
#define _LIBC_STRING_H

#include <kernel/types.h>

size_t strlen(const char* str);
char* strcpy(char* dest, const char* src);
char* strncpy(char* dest, const char* src, size_t n);
char* strcat(char* dest, const char* src);
char* strncat(char* dest, const char* src, size_t n);
int   strcmp(const char* s1, const char* s2);
int   strncmp(const char* s1, const char* s2, size_t n);
char* strchr(const char* str, int c);
char* strrchr(const char* str, int c);
char* strstr(const char* haystack, const char* needle);
char* strtok(char* str, const char* delim);
char* strdup(const char* s);
char* strpbrk(const char* s, const char* accept);

void* memset(void* s, int c, size_t n);
void* memcpy(void* dest, const void* src, size_t n);
void* memmove(void* dest, const void* src, size_t n);
int   memcmp(const void* s1, const void* s2, size_t n);
void* memchr(const void* s, int c, size_t n);

char* itoa(int value, char* str, int base);
int   atoi(const char* str);
long  strtol(const char* str, char** endptr, int base);
unsigned long strtoul(const char* str, char** endptr, int base);

#endif
