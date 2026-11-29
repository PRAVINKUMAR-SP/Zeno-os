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

void mouse_set_position(int x, int y) {
    if (x < 0) x = 0;
    if (x >= max_width) x = max_width - 1;
    if (y < 0) y = 0;
    if (y >= max_height) y = max_height - 1;
    mouse_state.x = x;
    mouse_state.y = y;
}

void mouse_process_byte(uint8_t data) {
    /* Critical PS/2 packet synchronization:
       Byte 0 of any valid standard PS/2 mouse packet MUST have bit 3 set to 1.
       If mouse_cycle is 0 and bit 3 is not set, discard this out-of-sync byte. */
    if (mouse_cycle == 0) {
        if ((data & 0x08) == 0) {
            return;
        }
    }

    mouse_bytes[mouse_cycle++] = (int8_t)data;

    if (mouse_cycle == 3) {
        mouse_cycle = 0;

        uint8_t flags = (uint8_t)mouse_bytes[0];
        if ((flags & 0x08) == 0) return;

        mouse_state.left_btn   = (flags & 0x01) != 0;
        mouse_state.right_btn  = (flags & 0x02) != 0;
        mouse_state.middle_btn = (flags & 0x04) != 0;

        int dx = mouse_bytes[1];
        int dy = mouse_bytes[2];

        if (flags & 0x10) dx |= 0xFFFFFF00; /* Negative X */
        if (flags & 0x20) dy |= 0xFFFFFF00; /* Negative Y */

        mouse_state.x += dx;
        mouse_state.y -= dy; /* Mouse Y is inverted in hardware */

        if (mouse_state.x < 0) mouse_state.x = 0;
        if (mouse_state.x >= max_width) mouse_state.x = max_width - 1;
        if (mouse_state.y < 0) mouse_state.y = 0;
        if (mouse_state.y >= max_height) mouse_state.y = max_height - 1;
    }
}

static void mouse_interrupt_handler(InterruptRegisters* regs) {
    (void)regs;
    while (inb(0x64) & 0x01) {
        uint8_t status = inb(0x64);
        uint8_t data = inb(0x60);
        if (status & 0x20) {
            mouse_process_byte(data);
        }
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

    /* Read and update controller config byte safely */
    mouse_wait_write();
    outb(0x64, 0x20);
    uint8_t status = mouse_read();
    status |= 0x03;   /* Enable both IRQ 1 (keyboard) and IRQ 12 (mouse) */
    status &= ~0x30;  /* Enable both keyboard and mouse clocks */
    status |= 0x40;   /* Enable translation */
    mouse_wait_write();
    outb(0x64, 0x60);
    mouse_wait_write();
    outb(0x60, status);

    /* Set defaults (0xF6) and enable reporting (0xF4) */
    mouse_write(0xF6);
    (void)mouse_read(); /* ACK */

    mouse_write(0xF4);
    (void)mouse_read(); /* ACK */
}

MouseState mouse_get_state(void) {
    return mouse_state;
}
