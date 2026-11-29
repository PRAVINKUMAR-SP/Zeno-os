#include "pmm.h"

#define MAX_PAGES (256 * 1024 * 1024 / PAGE_SIZE)
#define BITMAP_SIZE (MAX_PAGES / 8)

static uint8_t pmm_bitmap[BITMAP_SIZE];
static uint64_t total_pages = 0;
static uint64_t used_pages = 0;

static inline void set_bit(uint64_t page) {
    pmm_bitmap[page / 8] |= (1 << (page % 8));
}

static inline void clear_bit(uint64_t page) {
    pmm_bitmap[page / 8] &= ~(1 << (page % 8));
}

static inline int test_bit(uint64_t page) {
    return (pmm_bitmap[page / 8] & (1 << (page % 8))) != 0;
}

void pmm_init(BootInfo* boot_info) {
    (void)boot_info;
    total_pages = 256 * 1024 * 1024 / PAGE_SIZE; /* 65536 pages */
    used_pages = 0;

    for (uint64_t i = 0; i < BITMAP_SIZE; i++) {
        pmm_bitmap[i] = 0;
    }

    /* Mark first 4MB (1024 pages) as reserved for kernel code & stack */
    for (uint64_t i = 0; i < 1024; i++) {
        set_bit(i);
        used_pages++;
    }
}

void* pmm_alloc_page(void) {
    return pmm_alloc_pages(1);
}

void* pmm_alloc_pages(size_t count) {
    if (count == 0) return 0;

    for (uint64_t i = 1024; i + count < total_pages; i++) {
        int found = 1;
        for (size_t c = 0; c < count; c++) {
            if (test_bit(i + c)) {
                found = 0;
                i += c;
                break;
            }
        }
        if (found) {
            for (size_t c = 0; c < count; c++) {
                set_bit(i + c);
                used_pages++;
            }
            return (void*)(i * PAGE_SIZE);
        }
    }
    return 0;
}

void pmm_free_page(void* addr) {
    uint64_t page = (uint64_t)addr / PAGE_SIZE;
    if (page < total_pages && test_bit(page)) {
        clear_bit(page);
        used_pages--;
    }
}

uint64_t pmm_get_total_memory(void) {
    return total_pages * PAGE_SIZE;
}

uint64_t pmm_get_used_memory(void) {
    return used_pages * PAGE_SIZE;
}

uint64_t pmm_get_free_memory(void) {
    return (total_pages - used_pages) * PAGE_SIZE;
}
