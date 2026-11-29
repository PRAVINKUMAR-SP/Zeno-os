#include "heap.h"
#include "pmm.h"

#define FALLBACK_HEAP_SIZE (512 * 1024)
#define PMM_HEAP_PAGES     1024 /* 4 MiB kernel heap */

typedef struct BlockHeader {
    size_t size;
    int is_free;
    struct BlockHeader* next;
} BlockHeader;

static uint8_t fallback_pool[FALLBACK_HEAP_SIZE] __attribute__((aligned(4096)));
static BlockHeader* head_block = 0;
static uint64_t heap_total_bytes = 0;
static uint64_t heap_used = 0;

void heap_init(void) {
    void* mem = pmm_alloc_pages(PMM_HEAP_PAGES);
    if (mem != 0) {
        heap_total_bytes = (uint64_t)PMM_HEAP_PAGES * PAGE_SIZE;
        head_block = (BlockHeader*)mem;
    } else {
        heap_total_bytes = FALLBACK_HEAP_SIZE;
        head_block = (BlockHeader*)fallback_pool;
    }

    head_block->size = (size_t)heap_total_bytes - sizeof(BlockHeader);
    head_block->is_free = 1;
    head_block->next = 0;
    heap_used = sizeof(BlockHeader);
}

void* kmalloc(size_t size) {
    if (size == 0) return 0;
    size = (size + 15) & ~(size_t)15;

    BlockHeader* curr = head_block;
    while (curr != 0) {
        if (curr->is_free && curr->size >= size) {
            if (curr->size >= size + sizeof(BlockHeader) + 32) {
                BlockHeader* new_block = (BlockHeader*)((uint8_t*)curr + sizeof(BlockHeader) + size);
                new_block->size = curr->size - size - sizeof(BlockHeader);
                new_block->is_free = 1;
                new_block->next = curr->next;

                curr->size = size;
                curr->is_free = 0;
                curr->next = new_block;
            } else {
                curr->is_free = 0;
            }
            heap_used += curr->size;
            return (void*)((uint8_t*)curr + sizeof(BlockHeader));
        }
        curr = curr->next;
    }
    return 0;
}

void* kcalloc(size_t num, size_t size) {
    size_t total = num * size;
    void* ptr = kmalloc(total);
    if (ptr != 0) {
        uint8_t* p = (uint8_t*)ptr;
        for (size_t i = 0; i < total; i++) p[i] = 0;
    }
    return ptr;
}

void* krealloc(void* ptr, size_t new_size) {
    if (ptr == 0) return kmalloc(new_size);
    if (new_size == 0) {
        kfree(ptr);
        return 0;
    }

    BlockHeader* header = (BlockHeader*)((uint8_t*)ptr - sizeof(BlockHeader));
    if (header->size >= new_size) return ptr;

    void* new_ptr = kmalloc(new_size);
    if (new_ptr != 0) {
        uint8_t* src = (uint8_t*)ptr;
        uint8_t* dst = (uint8_t*)new_ptr;
        size_t copy_size = header->size < new_size ? header->size : new_size;
        for (size_t i = 0; i < copy_size; i++) dst[i] = src[i];
        kfree(ptr);
    }
    return new_ptr;
}

void kfree(void* ptr) {
    if (ptr == 0) return;

    BlockHeader* header = (BlockHeader*)((uint8_t*)ptr - sizeof(BlockHeader));
    header->is_free = 1;
    if (heap_used >= header->size) heap_used -= header->size;

    BlockHeader* curr = head_block;
    while (curr != 0 && curr->next != 0) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += sizeof(BlockHeader) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

uint64_t heap_get_used(void) {
    return heap_used;
}

uint64_t heap_get_total(void) {
    return heap_total_bytes;
}
