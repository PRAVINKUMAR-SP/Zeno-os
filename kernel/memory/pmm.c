#include "pmm.h"

/* Track up to 4 GiB physical RAM (1,048,576 4KB pages -> 128 KB bitmap) */
#define MAX_TRACKED_BYTES (4ULL * 1024ULL * 1024ULL * 1024ULL)
#define MAX_PAGES         (MAX_TRACKED_BYTES / PAGE_SIZE)
#define BITMAP_SIZE       (MAX_PAGES / 8)

static uint8_t pmm_bitmap[BITMAP_SIZE];
static uint64_t total_pages = 0;
static uint64_t highest_page = 0;
static uint64_t usable_pages = 0;
static uint64_t used_pages = 0;
static uint64_t detected_total_bytes = 0;

static inline void set_bit(uint64_t page) {
    if (page < MAX_PAGES) pmm_bitmap[page / 8] |= (uint8_t)(1U << (page % 8));
}

static inline void clear_bit(uint64_t page) {
    if (page < MAX_PAGES) pmm_bitmap[page / 8] &= (uint8_t)~(1U << (page % 8));
}

static inline int test_bit(uint64_t page) {
    if (page >= MAX_PAGES) return 1;
    return (pmm_bitmap[page / 8] & (1U << (page % 8))) != 0;
}

static void mark_region_free(uint64_t base, uint64_t length) {
    uint64_t start_page = (base + PAGE_SIZE - 1) / PAGE_SIZE;
    uint64_t end_page = (base + length) / PAGE_SIZE;
    if (end_page > MAX_PAGES) end_page = MAX_PAGES;
    if (end_page > highest_page) highest_page = end_page;

    for (uint64_t p = start_page; p < end_page; p++) {
        if (test_bit(p)) {
            clear_bit(p);
            if (used_pages > 0) used_pages--;
            usable_pages++;
        }
    }
}

static void mark_region_reserved(uint64_t base, uint64_t length) {
    uint64_t start_page = base / PAGE_SIZE;
    uint64_t end_page = (base + length + PAGE_SIZE - 1) / PAGE_SIZE;
    if (end_page > MAX_PAGES) end_page = MAX_PAGES;

    for (uint64_t p = start_page; p < end_page; p++) {
        if (!test_bit(p)) {
            set_bit(p);
            used_pages++;
            if (usable_pages > 0) usable_pages--;
        }
    }
}

void pmm_init(BootInfo* boot_info) {
    /* Start with all pages marked reserved */
    for (uint64_t i = 0; i < BITMAP_SIZE; i++) {
        pmm_bitmap[i] = 0xFF;
    }

    highest_page = 0;
    usable_pages = 0;
    used_pages = MAX_PAGES;
    detected_total_bytes = 0;

    if (boot_info != 0 && boot_info->mem_range_count > 0) {
        detected_total_bytes = boot_info->total_memory_bytes;
        for (uint32_t i = 0; i < boot_info->mem_range_count; i++) {
            const BootMemRange* r = &boot_info->mem_ranges[i];
            if (r->type == BOOT_MEM_USABLE) {
                mark_region_free(r->base, r->length);
            }
        }
    } else {
        /* Safe fallback if firmware provided no memory map */
        detected_total_bytes = 256ULL * 1024ULL * 1024ULL;
        mark_region_free(0x400000ULL, detected_total_bytes - 0x400000ULL);
    }

    total_pages = highest_page;
    used_pages = 0;
    for (uint64_t p = 0; p < total_pages; p++) {
        if (test_bit(p)) used_pages++;
    }

    /* Always reserve low 8 MB for BIOS/UEFI data, kernel text/bss/stack, BootInfo */
    mark_region_reserved(0, 8ULL * 1024ULL * 1024ULL);

    /* Always reserve GOP framebuffer physical memory */
    if (boot_info != 0 && boot_info->framebuffer_base != 0 && boot_info->framebuffer_size != 0) {
        mark_region_reserved(boot_info->framebuffer_base, boot_info->framebuffer_size);
    }
}

void* pmm_alloc_page(void) {
    return pmm_alloc_pages(1);
}

void* pmm_alloc_pages(size_t count) {
    if (count == 0) return 0;

    /* Search starting above 8 MB */
    for (uint64_t i = 2048; i + count <= total_pages; i++) {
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
    pmm_free_pages(addr, 1);
}

void pmm_free_pages(void* addr, size_t count) {
    uint64_t page = (uint64_t)addr / PAGE_SIZE;
    for (size_t c = 0; c < count; c++) {
        uint64_t p = page + c;
        if (p >= 2048 && p < total_pages && test_bit(p)) {
            clear_bit(p);
            if (used_pages > 0) used_pages--;
        }
    }
}

uint64_t pmm_get_total_memory(void) {
    return detected_total_bytes > 0 ? detected_total_bytes : (total_pages * PAGE_SIZE);
}

uint64_t pmm_get_usable_memory(void) {
    return total_pages * PAGE_SIZE;
}

uint64_t pmm_get_used_memory(void) {
    /* Count reserved pages above 8MB + kernel 8MB baseline */
    uint64_t free_bytes = pmm_get_free_memory();
    uint64_t tot = pmm_get_total_memory();
    return tot > free_bytes ? (tot - free_bytes) : 0;
}

uint64_t pmm_get_free_memory(void) {
    uint64_t free_pages = 0;
    for (uint64_t p = 2048; p < total_pages; p++) {
        if (!test_bit(p)) free_pages++;
    }
    return free_pages * PAGE_SIZE;
}
