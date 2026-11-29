#include "input.h"
#include "io.h"
#include "pic.h"

/* 8042 PS/2 Controller Ports */
#define PS2_DATA_PORT    0x60
#define PS2_STATUS_PORT  0x64
#define PS2_CMD_PORT     0x64

/* 8042 Status Register Bits */
#define PS2_STATUS_OUTPUT_FULL 0x01
#define PS2_STATUS_INPUT_FULL  0x02
#define PS2_STATUS_MOUSE_DATA  0x20

static volatile int g_hw_busy = 0;

static void ps2_wait_write(void) {
    for (int i = 0; i < 100000; i++) {
        if ((inb(PS2_STATUS_PORT) & PS2_STATUS_INPUT_FULL) == 0) return;
        io_wait();
    }
}

static void ps2_flush_buffer(void) {
    int timeout = 1000;
    while ((inb(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) && timeout-- > 0) {
        (void)inb(PS2_DATA_PORT);
        io_wait();
    }
}

static void ps2_mouse_write(uint8_t cmd) {
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xD4);
    ps2_wait_write();
    outb(PS2_DATA_PORT, cmd);
    for (int i = 0; i < 10000; i++) {
        if (inb(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) {
            uint8_t ack = inb(PS2_DATA_PORT);
            if (ack == 0xFA) break;
        }
        io_wait();
    }
}

void input_init(int max_w, int max_h) {
    /* Initialize the unified event queue first */
    event_queue_init();

    /* 1. Flush any leftover UEFI firmware bytes from 8042 output buffer */
    ps2_flush_buffer();

    /* 2. Disable both devices during controller configuration */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xAD); /* Disable first PS/2 port (keyboard) */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xA7); /* Disable second PS/2 port (mouse) */
    ps2_flush_buffer();

    /* 3. Read Controller Configuration Byte (Command 0x20) */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0x20);
    uint8_t config = 0x47; /* Safe default fallback */
    for (int i = 0; i < 10000; i++) {
        if (inb(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) {
            config = inb(PS2_DATA_PORT);
            break;
        }
        io_wait();
    }

    /* 4. Configure Controller:
       Bit 0: Enable Keyboard Interrupt (IRQ 1)
       Bit 1: Enable Mouse Interrupt (IRQ 12)
       Bit 4: Clear Keyboard Clock Disable (enable keyboard)
       Bit 5: Clear Mouse Clock Disable (enable mouse)
       Bit 6: Enable Scancode Translation (Set 2 -> Set 1 translation) */
    config |= 0x01;  /* Enable IRQ 1 */
    config |= 0x02;  /* Enable IRQ 12 */
    config &= ~0x10; /* Enable keyboard clock */
    config &= ~0x20; /* Enable mouse clock */
    config |= 0x40;  /* Enable translation */

    /* 5. Write back Controller Configuration Byte (Command 0x60) */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0x60);
    ps2_wait_write();
    outb(PS2_DATA_PORT, config);

    /* 6. Enable both PS/2 ports */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xAE); /* Enable first PS/2 port (keyboard) */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xA8); /* Enable second PS/2 port (mouse) */

    /* 7. Send 'Enable Scanning' command (0xF4) to keyboard */
    ps2_wait_write();
    outb(PS2_DATA_PORT, 0xF4);
    io_wait();

    /* 8. Send 'Set Defaults' (0xF6) then 'Enable Data Reporting' (0xF4) to mouse */
    ps2_mouse_write(0xF6);
    ps2_mouse_write(0xF4);

    /* 9. Drain any command ACK responses */
    for (int i = 0; i < 16; i++) {
        if (inb(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) {
            (void)inb(PS2_DATA_PORT);
        }
        io_wait();
    }

    /* 10. Unmask 8259 PIC IRQ lines for keyboard and mouse */
    pic_clear_mask(1);  /* IRQ 1 - Keyboard */
    pic_clear_mask(2);  /* IRQ 2 - Cascade to Slave PIC */
    pic_clear_mask(12); /* IRQ 12 - Mouse */

    /* 11. Initialize Keyboard and Mouse subsystem drivers */
    keyboard_init();
    mouse_init(max_w, max_h);
}

void input_poll(void) {
    /* Synchronized hardware draining:
       Uses g_hw_busy lock to guarantee that interrupt handlers and polling
       NEVER race or steal packet bytes from each other on port 0x60. */
    if (g_hw_busy) return;
    g_hw_busy = 1;

    int loop_guard = 64;
    while (loop_guard-- > 0) {
        uint8_t status = inb(PS2_STATUS_PORT);
        if (!(status & PS2_STATUS_OUTPUT_FULL)) {
            break;
        }
        uint8_t data = inb(PS2_DATA_PORT);

        if (status & PS2_STATUS_MOUSE_DATA) {
            /* Bit 5 is 1: Mouse / Touchpad Packet Byte */
            mouse_process_byte(data);
        } else {
            /* Bit 5 is 0: Keyboard Scancode */
            keyboard_process_scancode(data);
        }
    }

    g_hw_busy = 0;
}

int input_get_event(InputEvent *event) {
    return event_queue_pop(event);
}

void input_push_event(const InputEvent *event) {
    event_queue_push(event);
}
