#include "idt.h"
#include "../../drivers/pic.h"

static IdtEntry idt[256];
static IdtPtr idt_ptr;
static InterruptHandler interrupt_handlers[256];

extern void* isr_stub_table[256];

void idt_set_descriptor(uint8_t vector, void* isr, uint8_t flags) {
    uint64_t addr = (uint64_t)isr;
    idt[vector].isr_low = (uint16_t)(addr & 0xFFFF);
    idt[vector].kernel_cs = 0x08;
    idt[vector].ist = 0;
    idt[vector].attributes = flags;
    idt[vector].isr_mid = (uint16_t)((addr >> 16) & 0xFFFF);
    idt[vector].isr_high = (uint32_t)((addr >> 32) & 0xFFFFFFFF);
    idt[vector].reserved = 0;
}

void register_interrupt_handler(uint8_t vector, InterruptHandler handler) {
    interrupt_handlers[vector] = handler;
}

void isr_handler(InterruptRegisters* regs) {
    if (interrupt_handlers[regs->int_no] != 0) {
        interrupt_handlers[regs->int_no](regs);
    }

    /* Send EOI for hardware IRQs (vectors 32-47) */
    if (regs->int_no >= 32 && regs->int_no < 48) {
        pic_send_eoi((uint8_t)(regs->int_no - 32));
    }
}

void idt_init(void) {
    idt_ptr.limit = (sizeof(IdtEntry) * 256) - 1;
    idt_ptr.base = (uint64_t)&idt;

    for (int i = 0; i < 256; i++) {
        idt_set_descriptor((uint8_t)i, isr_stub_table[i], 0x8E);
        interrupt_handlers[i] = 0;
    }

    __asm__ volatile ("lidt %0" : : "m"(idt_ptr));
}
