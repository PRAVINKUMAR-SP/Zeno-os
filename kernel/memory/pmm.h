#ifndef ZENO_PMM_H
#define ZENO_PMM_H

#include <stdint.h>
#include <stddef.h>
#include "../../include/kernel/bootinfo.h"

#define PAGE_SIZE 4096

void pmm_init(BootInfo* boot_info);
void* pmm_alloc_page(void);
void* pmm_alloc_pages(size_t count);
void pmm_free_page(void* addr);
void pmm_free_pages(void* addr, size_t count);

uint64_t pmm_get_total_memory(void);
uint64_t pmm_get_used_memory(void);
uint64_t pmm_get_free_memory(void);
uint64_t pmm_get_usable_memory(void);

#endif
