#include "mouse.h"
#include "io.h"
#include "../arch/x86_64/idt.h"

static MouseState mouse_state;
static int max_width = 1280;
static int max_height = 800;

static uint8_t mouse_cycle = 0;
static int8_t mouse_bytes[3];

static void mouse_wait_write(void) {
    for (int i = 0; i < 100000; i++) {
        if ((inb(0x64) & 0x02) == 0) return;
    }
}

static void mouse_wait_read(void) {
    for (int i = 0; i < 100000; i++) {
        if ((inb(0x64) & 0x01) == 1) return;
    }
}

static void mouse_write(uint8_t write) {
    mouse_wait_write();
    outb(0x64, 0xD4);
    mouse_wait_write();
    outb(0x60, write);
}

static uint8_t mouse_read(void) {
    mouse_wait_read();
    return inb(0x60);
}

static void mouse_interrupt_handler(InterruptRegisters* regs) {
    (void)regs;
    uint8_t status = inb(0x64);
    if ((status & 0x20) == 0) return; /* Not from mouse */

    uint8_t data = inb(0x60);
    mouse_bytes[mouse_cycle++] = (int8_t)data;

    if (mouse_cycle == 3) {
        mouse_cycle = 0;

        uint8_t flags = (uint8_t)mouse_bytes[0];
        /* Discard invalid packet if bit 3 is not set */
        if ((flags & 0x08) == 0) return;

        mouse_state.left_btn = (flags & 0x01) != 0;
        mouse_state.right_btn = (flags & 0x02) != 0;
        mouse_state.middle_btn = (flags & 0x04) != 0;

        int dx = mouse_bytes[1];
        int dy = mouse_bytes[2];

        if (flags & 0x10) dx |= 0xFFFFFF00; /* Negative X */
        if (flags & 0x20) dy |= 0xFFFFFF00; /* Negative Y */

        mouse_state.x += dx;
        mouse_state.y -= dy; /* Mouse Y is inverted */

        if (mouse_state.x < 0) mouse_state.x = 0;
        if (mouse_state.x >= max_width) mouse_state.x = max_width - 1;
        if (mouse_state.y < 0) mouse_state.y = 0;
        if (mouse_state.y >= max_height) mouse_state.y = max_height - 1;
    }
}

void mouse_init(int max_w, int max_h) {
    max_width = max_w;
    max_height = max_h;
    mouse_state.x = max_w / 2;
    mouse_state.y = max_h / 2;
    mouse_state.left_btn = 0;
    mouse_state.right_btn = 0;
    mouse_state.middle_btn = 0;
    mouse_cycle = 0;

    /* Register IRQ 12 (vector 44) */
    register_interrupt_handler(44, mouse_interrupt_handler);

    /* Enable auxiliary mouse device */
    mouse_wait_write();
    outb(0x64, 0xA8);

    /* Enable interrupts in controller config byte */
    mouse_wait_write();
    outb(0x64, 0x20);
    uint8_t status = mouse_read();
    status |= 0x02; /* Enable mouse IRQ 12 */
    status &= ~0x20; /* Disable mouse clock disable */
    mouse_wait_write();
    outb(0x64, 0x60);
    mouse_wait_write();
    outb(0x60, status);

    /* Set defaults and enable reporting */
    mouse_write(0xF6);
    mouse_read(); /* ACK */

    mouse_write(0xF4);
    mouse_read(); /* ACK */
}

MouseState mouse_get_state(void) {
    return mouse_state;
}
