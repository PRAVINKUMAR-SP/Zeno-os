#include "pit.h"
#include "../../kernel/drivers/io.h"
#include "../../kernel/arch/x86_64/idt.h"
#include "../../kernel/arch/x86_64/cpu.h"

#define PIT_CH0_DATA 0x40
#define PIT_COMMAND  0x43
#define PIT_BASE_HZ  1193182U

static volatile uint64_t g_ticks = 0;
static uint32_t g_freq_hz = 250;

static void pit_irq_handler(InterruptRegisters* regs) {
    (void)regs;
    g_ticks++;
}

void pit_init(uint32_t frequency_hz) {
    if (frequency_hz < 20) frequency_hz = 20;
    if (frequency_hz > 1000) frequency_hz = 1000;
    g_freq_hz = frequency_hz;
    g_ticks = 0;

    uint32_t divisor = PIT_BASE_HZ / frequency_hz;
    if (divisor == 0) divisor = 1;
    if (divisor > 65535) divisor = 65535;

    outb(PIT_COMMAND, 0x36); /* Channel 0, lo/hi byte, mode 3 square wave */
    outb(PIT_CH0_DATA, (uint8_t)(divisor & 0xFF));
    outb(PIT_CH0_DATA, (uint8_t)((divisor >> 8) & 0xFF));

    register_interrupt_handler(32, pit_irq_handler);
}

uint64_t pit_get_ticks(void) {
    return g_ticks;
}

uint64_t pit_get_ms(void) {
    return (g_ticks * 1000ULL) / (uint64_t)g_freq_hz;
}

void pit_sleep_ms(uint64_t ms) {
    uint64_t start = pit_get_ms();
    while ((pit_get_ms() - start) < ms) {
        __asm__ volatile ("hlt");
    }
}
