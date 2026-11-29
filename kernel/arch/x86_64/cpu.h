#ifndef ZENO_CPU_H
#define ZENO_CPU_H

#include <stdint.h>

typedef struct {
    char     vendor[16];
    char     brand[52];
    uint32_t max_basic_leaf;
    uint32_t max_ext_leaf;
    uint32_t family;
    uint32_t model;
    uint32_t stepping;
    uint32_t logical_cpus;
    int      has_sse;
    int      has_sse2;
    int      has_avx;
    int      has_apic;
    int      has_tsc;
    uint64_t tsc_mhz;
} CpuInfo;

void cpu_init(void);
const CpuInfo* cpu_get_info(void);
uint64_t cpu_read_tsc(void);
void cpu_set_tsc_mhz(uint64_t mhz);

#endif
