/* ============================================================================
 * MagixOS - Standard Library Implementation
 * ============================================================================ */

#include <libc/stdlib.h>
#include <kernel/mm.h>
#include <libc/string.h>

void* malloc(size_t size)
{
    return kmalloc(size);
}

void* calloc(size_t nmemb, size_t size)
{
    size_t total = nmemb * size;
    void* ptr = kmalloc(total);
    if (ptr) memset(ptr, 0, total);
    return ptr;
}

void* realloc(void* ptr, size_t size)
{
    if (!ptr) return kmalloc(size);
    void* new_ptr = kmalloc(size);
    if (new_ptr) {
        memcpy(new_ptr, ptr, size);
        kfree(ptr);
    }
    return new_ptr;
}

void free(void* ptr)
{
    kfree(ptr);
}

int abs(int x)
{
    return x < 0 ? -x : x;
}

static unsigned int rand_seed = 1;

int rand(void)
{
    rand_seed = rand_seed * 1103515245 + 12345;
    return (rand_seed >> 16) & 0x7FFF;
}

void srand(unsigned int seed)
{
    rand_seed = seed;
}
