#include "cpu.h"

static CpuInfo g_cpu;

static inline void cpuid(uint32_t leaf, uint32_t subleaf,
                         uint32_t* eax, uint32_t* ebx, uint32_t* ecx, uint32_t* edx) {
    __asm__ volatile (
        "cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(leaf), "c"(subleaf)
    );
}

uint64_t cpu_read_tsc(void) {
    uint32_t lo = 0, hi = 0;
    __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

void cpu_set_tsc_mhz(uint64_t mhz) {
    g_cpu.tsc_mhz = mhz;
}

void cpu_init(void) {
    for (int i = 0; i < (int)sizeof(g_cpu); i++) {
        ((uint8_t*)&g_cpu)[i] = 0;
    }

    uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0;
    cpuid(0, 0, &eax, &ebx, &ecx, &edx);
    g_cpu.max_basic_leaf = eax;

    *(uint32_t*)&g_cpu.vendor[0] = ebx;
    *(uint32_t*)&g_cpu.vendor[4] = edx;
    *(uint32_t*)&g_cpu.vendor[8] = ecx;
    g_cpu.vendor[12] = 0;

    if (g_cpu.max_basic_leaf >= 1) {
        cpuid(1, 0, &eax, &ebx, &ecx, &edx);
        g_cpu.stepping     = eax & 0xF;
        g_cpu.model        = (eax >> 4) & 0xF;
        g_cpu.family       = (eax >> 8) & 0xF;
        if (g_cpu.family == 0xF) g_cpu.family += (eax >> 20) & 0xFF;
        if (g_cpu.family == 6 || g_cpu.family == 0xF) g_cpu.model += ((eax >> 16) & 0xF) << 4;

        g_cpu.logical_cpus = (ebx >> 16) & 0xFF;
        if (g_cpu.logical_cpus == 0) g_cpu.logical_cpus = 1;

        g_cpu.has_tsc  = (edx >> 4)  & 1;
        g_cpu.has_apic = (edx >> 9)  & 1;
        g_cpu.has_sse  = (edx >> 25) & 1;
        g_cpu.has_sse2 = (edx >> 26) & 1;
        g_cpu.has_avx  = (ecx >> 28) & 1;
    } else {
        g_cpu.logical_cpus = 1;
    }

    cpuid(0x80000000U, 0, &eax, &ebx, &ecx, &edx);
    g_cpu.max_ext_leaf = eax;

    if (g_cpu.max_ext_leaf >= 0x80000004U) {
        uint32_t* bp = (uint32_t*)g_cpu.brand;
        cpuid(0x80000002U, 0, &bp[0], &bp[1], &bp[2],  &bp[3]);
        cpuid(0x80000003U, 0, &bp[4], &bp[5], &bp[6],  &bp[7]);
        cpuid(0x80000004U, 0, &bp[8], &bp[9], &bp[10], &bp[11]);
        g_cpu.brand[48] = 0;

        /* Trim leading spaces in brand string */
        int lead = 0;
        while (g_cpu.brand[lead] == ' ') lead++;
        if (lead > 0) {
            int dst = 0;
            while (g_cpu.brand[lead]) g_cpu.brand[dst++] = g_cpu.brand[lead++];
            g_cpu.brand[dst] = 0;
        }
    } else {
        const char* fb = "x86-64 Compatible Processor";
        int i = 0;
        while (fb[i]) { g_cpu.brand[i] = fb[i]; i++; }
        g_cpu.brand[i] = 0;
    }

    g_cpu.tsc_mhz = 2400; /* Calibrated later by PIT */
}

const CpuInfo* cpu_get_info(void) {
    return &g_cpu;
}
