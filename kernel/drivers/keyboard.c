#include "keyboard.h"
#include "io.h"
#include "../arch/x86_64/idt.h"

#define KEYBOARD_BUFFER_SIZE 256

static KeyEvent key_buffer[KEYBOARD_BUFFER_SIZE];
static volatile int buf_head = 0;
static volatile int buf_tail = 0;
static int shift_pressed = 0;
static int ctrl_pressed  = 0;
static int alt_pressed   = 0;
static int caps_lock     = 0;
static int extended_e0   = 0;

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

static void push_event(uint16_t code) {
    if (code == 0) return;
    int next_head = (buf_head + 1) % KEYBOARD_BUFFER_SIZE;
    if (next_head != buf_tail) {
        key_buffer[buf_head].code  = code;
        key_buffer[buf_head].shift = (uint8_t)shift_pressed;
        key_buffer[buf_head].ctrl  = (uint8_t)ctrl_pressed;
        key_buffer[buf_head].alt   = (uint8_t)alt_pressed;
        buf_head = next_head;
    }
}

void keyboard_process_scancode(uint8_t scancode) {
    if (scancode == 0xE0) {
        extended_e0 = 1;
        return;
    }

    if (extended_e0) {
        extended_e0 = 0;
        if (scancode & 0x80) {
            if (scancode == (0x1D | 0x80)) ctrl_pressed = 0;
            if (scancode == (0x38 | 0x80)) alt_pressed = 0;
            return;
        }
        switch (scancode) {
            case 0x1D: ctrl_pressed = 1; break;
            case 0x38: alt_pressed = 1; break;
            case 0x48: push_event(KEY_UP); break;
            case 0x50: push_event(KEY_DOWN); break;
            case 0x4B: push_event(KEY_LEFT); break;
            case 0x4D: push_event(KEY_RIGHT); break;
            case 0x53: push_event(KEY_DELETE); break;
            case 0x47: push_event(KEY_HOME); break;
            case 0x4F: push_event(KEY_END); break;
            default: break;
        }
        return;
    }

    if (scancode == 0x2A || scancode == 0x36) { shift_pressed = 1; return; }
    if (scancode == (0x2A | 0x80) || scancode == (0x36 | 0x80)) { shift_pressed = 0; return; }
    if (scancode == 0x1D) { ctrl_pressed = 1; return; }
    if (scancode == (0x1D | 0x80)) { ctrl_pressed = 0; return; }
    if (scancode == 0x38) { alt_pressed = 1; return; }
    if (scancode == (0x38 | 0x80)) { alt_pressed = 0; return; }
    if (scancode == 0x3A) { caps_lock = !caps_lock; return; }

    if (scancode & 0x80) return;

    if (scancode >= 0x3B && scancode <= 0x3F) {
        push_event((uint16_t)(KEY_F1 + (scancode - 0x3B)));
        return;
    }

    if (scancode < 128) {
        char base = scancode_ascii_nomod[scancode];
        char c = shift_pressed ? scancode_ascii_shift[scancode] : base;

        if (caps_lock && base >= 'a' && base <= 'z') {
            c = shift_pressed ? base : (char)(base - 'a' + 'A');
        }

        if (ctrl_pressed && base != 0) {
            if (base == 'c') { push_event(KEY_CTRL_C); return; }
            if (base == 'v') { push_event(KEY_CTRL_V); return; }
            if (base == 'x') { push_event(KEY_CTRL_X); return; }
            if (base == 's') { push_event(KEY_CTRL_S); return; }
            if (base == 'z') { push_event(KEY_CTRL_Z); return; }
            if (base == 'y') { push_event(KEY_CTRL_Y); return; }
            if (base == 'f') { push_event(KEY_CTRL_F); return; }
            if (base == 'a') { push_event(KEY_CTRL_A); return; }
        }
        if (alt_pressed && base == ' ') {
            push_event(KEY_ALT_SPACE);
            return;
        }

        if (c != 0) {
            push_event((uint8_t)c);
        }
    }
}

static void keyboard_interrupt_handler(InterruptRegisters* regs) {
    (void)regs;
    while (inb(0x64) & 0x01) {
        uint8_t status = inb(0x64);
        uint8_t scancode = inb(0x60);
        if ((status & 0x20) == 0) {
            keyboard_process_scancode(scancode);
        }
    }
}

void keyboard_init(void) {
    buf_head = 0;
    buf_tail = 0;
    shift_pressed = 0;
    ctrl_pressed  = 0;
    alt_pressed   = 0;
    caps_lock     = 0;
    extended_e0   = 0;
    register_interrupt_handler(33, keyboard_interrupt_handler);
}

int keyboard_has_key(void) {
    return buf_head != buf_tail;
}

int keyboard_get_event(KeyEvent* ev) {
    if (buf_head == buf_tail) return 0;
    if (ev != 0) *ev = key_buffer[buf_tail];
    buf_tail = (buf_tail + 1) % KEYBOARD_BUFFER_SIZE;
    return 1;
}

char keyboard_get_char(void) {
    KeyEvent ev;
    if (!keyboard_get_event(&ev)) return 0;
    return (ev.code < 128) ? (char)ev.code : 0;
}
