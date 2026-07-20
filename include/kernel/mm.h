/* ============================================================================
 * MagixOS - Memory Manager
 * ============================================================================ */

#ifndef _KERNEL_MM_H
#define _KERNEL_MM_H

#include <kernel/types.h>

#define PAGE_SIZE 4096
#define PAGE_PRESENT  0x01
#define PAGE_WRITE    0x02
#define PAGE_USER     0x04
#define PAGE_ACCESSED 0x20
#define PAGE_DIRTY    0x40

typedef struct page {
    uint32_t present  : 1;
    uint32_t rw       : 1;
    uint32_t user     : 1;
    uint32_t accessed : 1;
    uint32_t dirty    : 1;
    uint32_t unused   : 7;
    uint32_t frame    : 20;
} __attribute__((packed)) page_t;

typedef struct page_table {
    page_t pages[1024];
} __attribute__((packed)) page_table_t;

typedef struct page_directory {
    page_table_t* tables[1024];
    uint32_t tables_physical[1024];
    uint32_t phys_addr;
} __attribute__((aligned(4096))) page_directory_t;

void pmm_init(uint32_t mem_size);
void* pmm_alloc_page(void);
void pmm_free_page(void* addr);
uint32_t pmm_get_free_count(void);
uint32_t pmm_get_total_count(void);

void vmm_init(void);
void vmm_switch_directory(page_directory_t* dir);
page_directory_t* vmm_get_directory(void);
page_t* vmm_get_page(uint32_t virt, int make, uint32_t flags);
void vmm_map_page(uint32_t virt, uint32_t phys, uint32_t flags);
void vmm_unmap_page(uint32_t virt);

void* kmalloc(size_t size);
void* kmalloc_aligned(size_t size);
void  kfree(void* ptr);

#endif
