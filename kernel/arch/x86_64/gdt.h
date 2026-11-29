#ifndef ZENO_GDT_H
#define ZENO_GDT_H

#include <stdint.h>

typedef struct __attribute__((packed)) {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} GdtEntry;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} GdtPtr;

void gdt_init(void);

#endif
