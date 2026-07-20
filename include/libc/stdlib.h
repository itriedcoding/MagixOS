/* ============================================================================
 * MagixOS - Standard Library (libc)
 * ============================================================================ */

#ifndef _LIBC_STDLIB_H
#define _LIBC_STDLIB_H

#include <kernel/types.h>

void* malloc(size_t size);
void* calloc(size_t nmemb, size_t size);
void* realloc(void* ptr, size_t size);
void  free(void* ptr);

int   abs(int x);
long  labs(long x);

int   rand(void);
void  srand(unsigned int seed);

int   system(const char* command);

#endif
