#ifndef ZENO_BOOTINFO_H
#define ZENO_BOOTINFO_H

#include <stdint.h>
#include <stddef.h>

#define MAX_BOOT_MEM_RANGES 128

#define BOOT_MEM_USABLE           1
#define BOOT_MEM_RESERVED         2
#define BOOT_MEM_ACPI_RECLAIMABLE 3
#define BOOT_MEM_ACPI_NVS         4

typedef struct {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint32_t pad;
} BootMemRange;

typedef struct {
    uint64_t framebuffer_base;
    uint64_t framebuffer_size;
    uint32_t screen_width;
    uint32_t screen_height;
    uint32_t pixels_per_scanline;
    uint32_t pixel_format; /* 0 = RGBX, 1 = BGRX */
    void*    memory_map;
    uint64_t memory_map_size;
    uint64_t memory_map_descriptor_size;
    uint64_t total_memory_bytes;
    uint64_t usable_memory_bytes;
    uint64_t acpi_rsdp_addr;
    uint32_t mem_range_count;
    uint32_t uefi_exited;
    char     firmware_vendor[32];
    uint32_t firmware_revision;
    uint32_t reserved;
    BootMemRange mem_ranges[MAX_BOOT_MEM_RANGES];
} BootInfo;

#endif
