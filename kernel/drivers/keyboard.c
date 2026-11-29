#include "keyboard.h"
#include "io.h"
#include "../arch/x86_64/idt.h"

#define KEYBOARD_BUFFER_SIZE 256

static char key_buffer[KEYBOARD_BUFFER_SIZE];
static volatile int buf_head = 0;
static volatile int buf_tail = 0;
static int shift_pressed = 0;

static const char scancode_ascii_nomod[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, /* Ctrl */
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, /* Left Shift */
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',
    0, /* Right Shift */
    '*', 0, /* Alt */
    ' ', /* Space */
    0, /* Caps lock */
};

static const char scancode_ascii_shift[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0,
    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?',
    0,
    '*', 0,
    ' ',
    0,
};

static void keyboard_interrupt_handler(InterruptRegisters* regs) {
    (void)regs;
    uint8_t scancode = inb(0x60);

    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;
        return;
    }
    if (scancode == (0x2A | 0x80) || scancode == (0x36 | 0x80)) {
        shift_pressed = 0;
        return;
    }

    /* Key release */
    if (scancode & 0x80) {
        return;
    }

    char c = 0;
    if (scancode < 128) {
        c = shift_pressed ? scancode_ascii_shift[scancode] : scancode_ascii_nomod[scancode];
    }

    if (c != 0) {
        int next_head = (buf_head + 1) % KEYBOARD_BUFFER_SIZE;
        if (next_head != buf_tail) {
            key_buffer[buf_head] = c;
            buf_head = next_head;
        }
    }
}

void keyboard_init(void) {
    buf_head = 0;
    buf_tail = 0;
    shift_pressed = 0;

    /* Register IRQ 1 (vector 33) */
    register_interrupt_handler(33, keyboard_interrupt_handler);
}

int keyboard_has_key(void) {
    return buf_head != buf_tail;
}

char keyboard_get_char(void) {
    if (buf_head == buf_tail) return 0;
    char c = key_buffer[buf_tail];
    buf_tail = (buf_tail + 1) % KEYBOARD_BUFFER_SIZE;
    return c;
}
