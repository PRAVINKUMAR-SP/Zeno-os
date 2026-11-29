#include "gdt.h"

static GdtEntry gdt[5];
static GdtPtr gdt_ptr;

static void set_gdt_gate(int num, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
    gdt[num].base_low = (base & 0xFFFF);
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high = (base >> 24) & 0xFF;

    gdt[num].limit_low = (limit & 0xFFFF);
    gdt[num].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[num].access = access;
}

void gdt_init(void) {
    gdt_ptr.limit = (sizeof(GdtEntry) * 5) - 1;
    gdt_ptr.base = (uint64_t)&gdt;

    /* 0: Null Descriptor */
    set_gdt_gate(0, 0, 0, 0, 0);

    /* 1: Kernel 64-bit Code (0x08) */
    set_gdt_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xAF);

    /* 2: Kernel 64-bit Data (0x10) */
    set_gdt_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);

    /* 3: User 64-bit Data (0x18) */
    set_gdt_gate(3, 0, 0xFFFFFFFF, 0xF2, 0xCF);

    /* 4: User 64-bit Code (0x20) */
    set_gdt_gate(4, 0, 0xFFFFFFFF, 0xFA, 0xAF);

    /* Load GDT register and reload CS (0x08) & DS/SS/ES (0x10) */
    extern void gdt_flush(GdtPtr* ptr);
    gdt_flush(&gdt_ptr);
}
