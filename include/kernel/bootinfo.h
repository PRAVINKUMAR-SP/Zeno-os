#ifndef ZENO_BOOTINFO_H
#define ZENO_BOOTINFO_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t type;
    uint32_t pad;
    uint64_t physical_start;
    uint64_t virtual_start;
    uint64_t number_of_pages;
    uint64_t attribute;
} MemoryDescriptor;

typedef struct {
    uint64_t framebuffer_base;
    uint64_t framebuffer_size;
    uint32_t screen_width;
    uint32_t screen_height;
    uint32_t pixels_per_scanline;
    uint32_t pixel_format;
    void*    memory_map;
    uint64_t memory_map_size;
    uint64_t memory_map_descriptor_size;
    uint64_t total_memory_bytes;
} BootInfo;

#endif
