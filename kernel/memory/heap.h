#ifndef ZENO_HEAP_H
#define ZENO_HEAP_H

#include <stdint.h>
#include <stddef.h>

void heap_init(void);
void* kmalloc(size_t size);
void* kcalloc(size_t num, size_t size);
void* krealloc(void* ptr, size_t new_size);
void kfree(void* ptr);

uint64_t heap_get_used(void);
uint64_t heap_get_total(void);

#endif
