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
static int g_has_mouse_port = 0;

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
    if (!g_has_mouse_port) return;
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

int input_has_hardware_mouse(void) {
    return g_has_mouse_port;
}

void input_init(int max_w, int max_h) {
    /* Initialize the unified event queue first */
    event_queue_init();

    /* 1. Flush any leftover UEFI firmware bytes from 8042 output buffer */
    ps2_flush_buffer();

    /* 2. Disable first PS/2 port (keyboard) during configuration */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xAD);
    ps2_flush_buffer();

    /* 3. Test if a second PS/2 port (mouse) physically exists */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xA8); /* Enable 2nd port */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0x20); /* Read config byte */
    uint8_t test_cfg = 0xFF;
    for (int i = 0; i < 5000; i++) {
        if (inb(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) {
            test_cfg = inb(PS2_DATA_PORT);
            break;
        }
        io_wait();
    }

    /* Bit 5 of config byte: 0 = clock enabled (dual-channel PS/2 present)
                            1 = clock disabled (single-channel keyboard-only, typical on modern laptops) */
    if (test_cfg != 0xFF && (test_cfg & 0x20) == 0) {
        g_has_mouse_port = 1;
    } else {
        g_has_mouse_port = 0;
    }

    /* 4. Configure Controller:
       Bit 0: Enable Keyboard Interrupt (IRQ 1)
       Bit 4: Clear Keyboard Clock Disable (enable keyboard)
       Bit 6: Enable Scancode Translation (Set 2 -> Set 1 translation)
       If mouse port exists:
       Bit 1: Enable Mouse Interrupt (IRQ 12)
       Bit 5: Clear Mouse Clock Disable */
    uint8_t config = 0x41; /* IRQ 1 + Translate */
    if (g_has_mouse_port) {
        config |= 0x02; /* IRQ 12 */
    }

    /* 5. Write back Controller Configuration Byte (Command 0x60) */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0x60);
    ps2_wait_write();
    outb(PS2_DATA_PORT, config);

    /* 6. Enable Keyboard port */
    ps2_wait_write();
    outb(PS2_CMD_PORT, 0xAE);

    /* If dual-channel, also re-enable Mouse port */
    if (g_has_mouse_port) {
        ps2_wait_write();
        outb(PS2_CMD_PORT, 0xA8);
    }

    /* 7. Send 'Enable Scanning' command (0xF4) to keyboard */
    ps2_wait_write();
    outb(PS2_DATA_PORT, 0xF4);
    io_wait();

    /* 8. If mouse port is present, initialize mouse streaming */
    if (g_has_mouse_port) {
        ps2_mouse_write(0xF6); /* Set defaults */
        ps2_mouse_write(0xF4); /* Enable data reporting */
    }

    /* 9. Drain any remaining command ACK responses */
    for (int i = 0; i < 16; i++) {
        if (inb(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) {
            (void)inb(PS2_DATA_PORT);
        }
        io_wait();
    }

    /* 10. Unmask 8259 PIC IRQ lines */
    pic_clear_mask(1); /* IRQ 1 - Keyboard */
    pic_clear_mask(2); /* IRQ 2 - Cascade to Slave PIC */
    if (g_has_mouse_port) {
        pic_clear_mask(12); /* IRQ 12 - Mouse */
    }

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

        if (g_has_mouse_port && (status & PS2_STATUS_MOUSE_DATA)) {
            /* Dual-channel: Mouse packet byte */
            mouse_process_byte(data);
        } else {
            /* Single-channel or Keyboard: Keyboard scancode */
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
