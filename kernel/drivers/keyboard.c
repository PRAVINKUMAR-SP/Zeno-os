#include "keyboard.h"
#include "event_queue.h"
#include "input.h"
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

static void push_event_internal(uint16_t code, int is_down) {
    if (code == 0) return;

    if (is_down) {
        int next_head = (buf_head + 1) % KEYBOARD_BUFFER_SIZE;
        if (next_head != buf_tail) {
            key_buffer[buf_head].code  = code;
            key_buffer[buf_head].shift = (uint8_t)shift_pressed;
            key_buffer[buf_head].ctrl  = (uint8_t)ctrl_pressed;
            key_buffer[buf_head].alt   = (uint8_t)alt_pressed;
            buf_head = next_head;
        }
    }

    /* Also submit to Unified Input Event Queue */
    InputEvent ev;
    ev.type = is_down ? INPUT_KEY_DOWN : INPUT_KEY_UP;
    ev.key = code;
    ev.buttons = 0;
    ev.x = 0;
    ev.y = 0;
    ev.delta_x = 0;
    ev.delta_y = 0;
    event_queue_push(&ev);
}

void keyboard_process_scancode(uint8_t scancode) {
    if (scancode == 0xE0) {
        extended_e0 = 1;
        return;
    }

    if (extended_e0) {
        extended_e0 = 0;
        int is_release = (scancode & 0x80) != 0;
        uint8_t code = scancode & 0x7F;

        if (code == 0x1D) { ctrl_pressed = !is_release; return; }
        if (code == 0x38) { alt_pressed = !is_release; return; }

        if (is_release) return;

        switch (code) {
            case 0x1D: ctrl_pressed = 1; break;
            case 0x38: alt_pressed = 1; break;
            case 0x1C: /* Keypad Enter */
                push_event_internal(KEY_ENTER, 1);
                break;
            case 0x48: push_event_internal(KEY_UP, 1); break;
            case 0x50: push_event_internal(KEY_DOWN, 1); break;
            case 0x4B: push_event_internal(KEY_LEFT, 1); break;
            case 0x4D: push_event_internal(KEY_RIGHT, 1); break;
            case 0x53: push_event_internal(KEY_DELETE, 1); break;
            case 0x47: push_event_internal(KEY_HOME, 1); break;
            case 0x4F: push_event_internal(KEY_END, 1); break;
            case 0x49: push_event_internal(KEY_PAGEUP, 1); break;
            case 0x51: push_event_internal(KEY_PAGEDOWN, 1); break;
            case 0x5B: /* Left Windows Key */
            case 0x5C: /* Right Windows Key */
                push_event_internal(KEY_WIN, 1);
                break;
            default: break;
        }
        return;
    }

    /* Modifier tracking */
    if (scancode == 0x2A || scancode == 0x36) { shift_pressed = 1; return; }
    if (scancode == (0x2A | 0x80) || scancode == (0x36 | 0x80)) { shift_pressed = 0; return; }
    if (scancode == 0x1D) { ctrl_pressed = 1; return; }
    if (scancode == (0x1D | 0x80)) { ctrl_pressed = 0; return; }
    if (scancode == 0x38) { alt_pressed = 1; return; }
    if (scancode == (0x38 | 0x80)) { alt_pressed = 0; return; }
    if (scancode == 0x3A) { caps_lock = !caps_lock; return; }

    if (scancode & 0x80) {
        /* Key release */
        uint8_t released = scancode & 0x7F;
        if (released < 128) {
            char base = scancode_ascii_nomod[released];
            if (base != 0) {
                push_event_internal((uint8_t)base, 0);
            }
        }
        return;
    }

    /* Global Shortcut: Alt + F4 (Close Window) */
    if (alt_pressed && scancode == 0x3E) {
        push_event_internal(KEY_ALT_F4, 1);
        return;
    }

    /* Tab and Shift + Tab */
    if (scancode == 0x0F) {
        if (shift_pressed) {
            push_event_internal(KEY_SHIFT_TAB, 1);
        } else {
            push_event_internal(KEY_TAB, 1);
        }
        return;
    }

    /* Function Keys F1..F5 */
    if (scancode >= 0x3B && scancode <= 0x3F) {
        push_event_internal((uint16_t)(KEY_F1 + (scancode - 0x3B)), 1);
        return;
    }

    if (scancode < 128) {
        char base = scancode_ascii_nomod[scancode];
        char c = shift_pressed ? scancode_ascii_shift[scancode] : base;

        if (caps_lock && base >= 'a' && base <= 'z') {
            c = shift_pressed ? base : (char)(base - 'a' + 'A');
        }

        if (ctrl_pressed && base != 0) {
            if (base == 'c') { push_event_internal(KEY_CTRL_C, 1); return; }
            if (base == 'v') { push_event_internal(KEY_CTRL_V, 1); return; }
            if (base == 'x') { push_event_internal(KEY_CTRL_X, 1); return; }
            if (base == 's') { push_event_internal(KEY_CTRL_S, 1); return; }
            if (base == 'z') { push_event_internal(KEY_CTRL_Z, 1); return; }
            if (base == 'y') { push_event_internal(KEY_CTRL_Y, 1); return; }
            if (base == 'f') { push_event_internal(KEY_CTRL_F, 1); return; }
            if (base == 'a') { push_event_internal(KEY_CTRL_A, 1); return; }
            if (base == 'n') { push_event_internal(KEY_CTRL_N, 1); return; }
            if (base == 'o') { push_event_internal(KEY_CTRL_O, 1); return; }
        }
        if (alt_pressed && base == ' ') {
            push_event_internal(KEY_ALT_SPACE, 1);
            return;
        }

        if (c != 0) {
            push_event_internal((uint8_t)c, 1);
        }
    }
}

static void keyboard_interrupt_handler(InterruptRegisters* regs) {
    (void)regs;
    /* Use the synchronized input_poll to avoid racing with polling */
    input_poll();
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
