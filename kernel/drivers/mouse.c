#include "mouse.h"
#include "event_queue.h"
#include "input.h"
#include "io.h"
#include "../arch/x86_64/idt.h"

static MouseState mouse_state;
static int max_width = 1280;
static int max_height = 800;

static uint8_t mouse_cycle = 0;
static int8_t mouse_bytes[4];
static int prev_left_btn = 0;
static int prev_right_btn = 0;
static int prev_middle_btn = 0;

void mouse_set_position(int x, int y) {
    if (x < 0) x = 0;
    if (x >= max_width) x = max_width - 1;
    if (y < 0) y = 0;
    if (y >= max_height) y = max_height - 1;
    mouse_state.x = x;
    mouse_state.y = y;

    InputEvent ev;
    ev.type = INPUT_POINTER_MOVE;
    ev.x = x;
    ev.y = y;
    ev.delta_x = 0;
    ev.delta_y = 0;
    ev.key = 0;
    ev.buttons = (mouse_state.left_btn ? 1 : 0) | (mouse_state.right_btn ? 2 : 0) | (mouse_state.middle_btn ? 4 : 0);
    event_queue_push(&ev);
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

        int new_left   = (flags & 0x01) != 0;
        int new_right  = (flags & 0x02) != 0;
        int new_middle = (flags & 0x04) != 0;

        int dx = mouse_bytes[1];
        int dy = mouse_bytes[2];

        if (flags & 0x10) dx |= 0xFFFFFF00; /* Negative X */
        if (flags & 0x20) dy |= 0xFFFFFF00; /* Negative Y */

        /* Discard wild overflows */
        if (flags & 0xC0) {
            dx = 0;
            dy = 0;
        }

        mouse_state.x += dx;
        mouse_state.y -= dy; /* Mouse Y is inverted in hardware */

        if (mouse_state.x < 0) mouse_state.x = 0;
        if (mouse_state.x >= max_width) mouse_state.x = max_width - 1;
        if (mouse_state.y < 0) mouse_state.y = 0;
        if (mouse_state.y >= max_height) mouse_state.y = max_height - 1;

        mouse_state.left_btn   = new_left;
        mouse_state.right_btn  = new_right;
        mouse_state.middle_btn = new_middle;

        uint32_t btn_mask = (new_left ? 1 : 0) | (new_right ? 2 : 0) | (new_middle ? 4 : 0);

        /* 1. Pointer move event */
        if (dx != 0 || dy != 0) {
            InputEvent ev;
            ev.type = INPUT_POINTER_MOVE;
            ev.x = mouse_state.x;
            ev.y = mouse_state.y;
            ev.delta_x = dx;
            ev.delta_y = -dy;
            ev.key = 0;
            ev.buttons = btn_mask;
            event_queue_push(&ev);
        }

        /* 2. Left button press/release events */
        if (new_left && !prev_left_btn) {
            InputEvent ev;
            ev.type = INPUT_BUTTON_DOWN;
            ev.x = mouse_state.x;
            ev.y = mouse_state.y;
            ev.delta_x = 0;
            ev.delta_y = 0;
            ev.key = 0;
            ev.buttons = 1; /* Left */
            event_queue_push(&ev);
        } else if (!new_left && prev_left_btn) {
            InputEvent ev;
            ev.type = INPUT_BUTTON_UP;
            ev.x = mouse_state.x;
            ev.y = mouse_state.y;
            ev.delta_x = 0;
            ev.delta_y = 0;
            ev.key = 0;
            ev.buttons = 1;
            event_queue_push(&ev);
        }

        /* 3. Right button press/release events */
        if (new_right && !prev_right_btn) {
            InputEvent ev;
            ev.type = INPUT_BUTTON_DOWN;
            ev.x = mouse_state.x;
            ev.y = mouse_state.y;
            ev.delta_x = 0;
            ev.delta_y = 0;
            ev.key = 0;
            ev.buttons = 2; /* Right */
            event_queue_push(&ev);
        } else if (!new_right && prev_right_btn) {
            InputEvent ev;
            ev.type = INPUT_BUTTON_UP;
            ev.x = mouse_state.x;
            ev.y = mouse_state.y;
            ev.delta_x = 0;
            ev.delta_y = 0;
            ev.key = 0;
            ev.buttons = 2;
            event_queue_push(&ev);
        }

        prev_left_btn   = new_left;
        prev_right_btn  = new_right;
        prev_middle_btn = new_middle;
    }
}

static void mouse_interrupt_handler(InterruptRegisters* regs) {
    (void)regs;
    /* Synchronized drain shared with input_poll() */
    input_poll();
}

void mouse_init(int max_w, int max_h) {
    max_width = max_w;
    max_height = max_h;
    mouse_state.x = max_w / 2;
    mouse_state.y = max_h / 2;
    mouse_state.left_btn = 0;
    mouse_state.right_btn = 0;
    mouse_state.middle_btn = 0;
    prev_left_btn = 0;
    prev_right_btn = 0;
    prev_middle_btn = 0;
    mouse_cycle = 0;

    /* Register IRQ 12 (vector 44) */
    register_interrupt_handler(44, mouse_interrupt_handler);
}

MouseState mouse_get_state(void) {
    return mouse_state;
}
