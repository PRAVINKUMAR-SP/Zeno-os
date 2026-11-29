#ifndef ZENO_IDT_H
#define ZENO_IDT_H

#include <stdint.h>

typedef struct __attribute__((packed)) {
    uint16_t isr_low;
    uint16_t kernel_cs;
    uint8_t  ist;
    uint8_t  attributes;
    uint16_t isr_mid;
    uint32_t isr_high;
    uint32_t reserved;
} IdtEntry;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} IdtPtr;

typedef struct {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t int_no, err_code;
    uint64_t rip, cs, rflags, rsp, ss;
} InterruptRegisters;

typedef void (*InterruptHandler)(InterruptRegisters* regs);

void idt_init(void);
void idt_set_descriptor(uint8_t vector, void* isr, uint8_t flags);
void register_interrupt_handler(uint8_t vector, InterruptHandler handler);

#endif
