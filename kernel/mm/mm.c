/* ============================================================================
 * MagixOS - Physical Memory Manager (PMM)
 * Bitmap-based page frame allocator
 * ============================================================================ */

#include <kernel/mm.h>
#include <kernel/kernel.h>
#include <libc/string.h>

#define PAGE_FRAME_SIZE 4096

static uint32_t* pmm_bitmap = NULL;
static uint32_t pmm_total_frames = 0;
static uint32_t pmm_used_frames = 0;
static uint32_t pmm_bitmap_size = 0;

extern uint32_t __kernel_end;

static void pmm_set_frame(uint32_t frame_addr)
{
    uint32_t frame = frame_addr / PAGE_FRAME_SIZE;
    uint32_t idx = frame / 32;
    uint32_t off = frame % 32;
    pmm_bitmap[idx] |= (1 << off);
}

static void pmm_clear_frame(uint32_t frame_addr)
{
    uint32_t frame = frame_addr / PAGE_FRAME_SIZE;
    uint32_t idx = frame / 32;
    uint32_t off = frame % 32;
    pmm_bitmap[idx] &= ~(1 << off);
}

static int pmm_test_frame(uint32_t frame_addr)
{
    uint32_t frame = frame_addr / PAGE_FRAME_SIZE;
    uint32_t idx = frame / 32;
    uint32_t off = frame % 32;
    return (pmm_bitmap[idx] & (1 << off)) != 0;
}

static uint32_t pmm_find_first_free(void)
{
    for (uint32_t i = 0; i < pmm_bitmap_size / 32; i++) {
        if (pmm_bitmap[i] != 0xFFFFFFFF) {
            for (int j = 0; j < 32; j++) {
                if (!(pmm_bitmap[i] & (1 << j))) {
                    return i * 32 + j;
                }
            }
        }
    }
    return 0; /* No free frames */
}

void pmm_init(uint32_t mem_size)
{
    pmm_total_frames = mem_size / PAGE_FRAME_SIZE;
    pmm_bitmap_size = (pmm_total_frames / 32) * sizeof(uint32_t);

    /* Place bitmap right after kernel */
    pmm_bitmap = (uint32_t*)((uint32_t)&__kernel_end + 0x1000);

    /* Clear bitmap (all frames free) */
    memset(pmm_bitmap, 0, pmm_bitmap_size);

    /* Mark first 1MB + kernel as used */
    for (uint32_t i = 0; i < ((uint32_t)&__kernel_end + pmm_bitmap_size + 0x2000) / PAGE_FRAME_SIZE; i++) {
        pmm_set_frame(i * PAGE_FRAME_SIZE);
    }

    pmm_used_frames = ((uint32_t)&__kernel_end + pmm_bitmap_size + 0x2000) / PAGE_FRAME_SIZE;
}

void* pmm_alloc_page(void)
{
    uint32_t frame = pmm_find_first_free();
    if (frame == 0) {
        return NULL; /* Out of memory */
    }

    pmm_set_frame(frame * PAGE_FRAME_SIZE);
    pmm_used_frames++;

    return (void*)(frame * PAGE_FRAME_SIZE);
}

void pmm_free_page(void* addr)
{
    uint32_t frame = (uint32_t)addr / PAGE_FRAME_SIZE;
    if (pmm_test_frame((uint32_t)addr)) {
        pmm_clear_frame((uint32_t)addr);
        pmm_used_frames--;
    }
}

uint32_t pmm_get_free_count(void)
{
    return pmm_total_frames - pmm_used_frames;
}

uint32_t pmm_get_total_count(void)
{
    return pmm_total_frames;
}

/* ============================================================================
 * Virtual Memory Manager (VMM)
 * ============================================================================ */

static page_directory_t* current_directory = NULL;
static page_directory_t* kernel_directory = NULL;

static page_table_t* vmm_create_table(void)
{
    page_table_t* table = (page_table_t*)pmm_alloc_page();
    if (table) {
        memset(table, 0, sizeof(page_table_t));
    }
    return table;
}

void vmm_init(void)
{
    kernel_directory = (page_directory_t*)pmm_alloc_page();
    memset(kernel_directory, 0, sizeof(page_directory_t));
    kernel_directory->phys_addr = (uint32_t)kernel_directory;

    /* Identity map first 4MB (kernel space) */
    for (uint32_t i = 0; i < 1024 * 1024 * 4; i += PAGE_SIZE) {
        vmm_map_page(i, i, PAGE_PRESENT | PAGE_WRITE);
    }

    current_directory = kernel_directory;
    vmm_switch_directory(kernel_directory);
}

void vmm_map_page(uint32_t virt, uint32_t phys, uint32_t flags)
{
    uint32_t table_idx = virt / (1024 * PAGE_SIZE);
    uint32_t page_idx = (virt / PAGE_SIZE) % 1024;

    if (!current_directory->tables[table_idx]) {
        current_directory->tables[table_idx] = vmm_create_table();
        current_directory->tables_physical[table_idx] =
            (uint32_t)current_directory->tables[table_idx] | (flags & 0x7);
    }

    current_directory->tables[table_idx]->pages[page_idx].frame = phys / PAGE_SIZE;
    current_directory->tables[table_idx]->pages[page_idx].present = 1;
    current_directory->tables[table_idx]->pages[page_idx].rw = (flags & PAGE_WRITE) ? 1 : 0;
    current_directory->tables[table_idx]->pages[page_idx].user = (flags & PAGE_USER) ? 1 : 0;
}

void vmm_unmap_page(uint32_t virt)
{
    uint32_t table_idx = virt / (1024 * PAGE_SIZE);
    uint32_t page_idx = (virt / PAGE_SIZE) % 1024;

    if (current_directory->tables[table_idx]) {
        current_directory->tables[table_idx]->pages[page_idx].present = 0;
        current_directory->tables[table_idx]->pages[page_idx].frame = 0;
    }
}

page_t* vmm_get_page(uint32_t virt, int make, uint32_t flags)
{
    uint32_t table_idx = virt / (1024 * PAGE_SIZE);
    uint32_t page_idx = (virt / PAGE_SIZE) % 1024;

    if (current_directory->tables[table_idx]) {
        return &current_directory->tables[table_idx]->pages[page_idx];
    }

    if (make) {
        current_directory->tables[table_idx] = vmm_create_table();
        current_directory->tables_physical[table_idx] =
            (uint32_t)current_directory->tables[table_idx] | (flags & 0x7);
        return &current_directory->tables[table_idx]->pages[page_idx];
    }

    return NULL;
}

void vmm_switch_directory(page_directory_t* dir)
{
    current_directory = dir;
    __asm__ volatile("mov %0, %%cr3" :: "r"(dir->phys_addr));

    uint32_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;
    __asm__ volatile("mov %0, %%cr0" :: "r"(cr0));
}

page_directory_t* vmm_get_directory(void)
{
    return current_directory;
}

/* ============================================================================
 * Kernel Heap Allocator (simple slab-like allocator)
 * ============================================================================ */

typedef struct heap_block {
    uint32_t size;
    int free;
    struct heap_block* next;
} heap_block_t;

#define HEAP_START 0x400000
#define HEAP_END   0x800000

static heap_block_t* heap_head = NULL;

static void heap_init(void)
{
    heap_head = (heap_block_t*)HEAP_START;
    heap_head->size = HEAP_END - HEAP_START - sizeof(heap_block_t);
    heap_head->free = 1;
    heap_head->next = NULL;
}

void* kmalloc(size_t size)
{
    if (!heap_head) heap_init();

    heap_block_t* block = heap_head;
    while (block) {
        if (block->free && block->size >= size) {
            /* Split block if large enough */
            if (block->size > size + sizeof(heap_block_t) + 16) {
                heap_block_t* new_block = (heap_block_t*)((uint8_t*)block + sizeof(heap_block_t) + size);
                new_block->size = block->size - size - sizeof(heap_block_t);
                new_block->free = 1;
                new_block->next = block->next;
                block->next = new_block;
                block->size = size;
            }
            block->free = 0;
            return (void*)((uint8_t*)block + sizeof(heap_block_t));
        }
        block = block->next;
    }

    return NULL;
}

void* kmalloc_aligned(size_t size)
{
    uint32_t addr = (uint32_t)kmalloc(size + PAGE_SIZE);
    if (addr == 0) return NULL;
    addr = ALIGN(addr, PAGE_SIZE);
    return (void*)addr;
}

void kfree(void* ptr)
{
    if (!ptr) return;

    heap_block_t* block = (heap_block_t*)((uint8_t*)ptr - sizeof(heap_block_t));
    block->free = 1;

    /* Merge consecutive free blocks */
    heap_block_t* current = heap_head;
    while (current && current->next) {
        if (current->free && current->next->free) {
            current->size += sizeof(heap_block_t) + current->next->size;
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}
