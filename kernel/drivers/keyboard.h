#ifndef ZENO_KEYBOARD_H
#define ZENO_KEYBOARD_H

#include <stdint.h>

/* Special virtual key codes >= 0x80 returned by keyboard_get_event() */
#define KEY_NONE       0
#define KEY_ESC        27
#define KEY_UP         0x81
#define KEY_DOWN       0x82
#define KEY_LEFT       0x83
#define KEY_RIGHT      0x84
#define KEY_DELETE     0x85
#define KEY_HOME       0x86
#define KEY_END        0x87
#define KEY_F1         0x88
#define KEY_F2         0x89
#define KEY_F3         0x8A
#define KEY_F4         0x8B
#define KEY_F5         0x8C
#define KEY_CTRL_C     0x90
#define KEY_CTRL_V     0x91
#define KEY_CTRL_X     0x92
#define KEY_CTRL_S     0x93
#define KEY_CTRL_Z     0x94
#define KEY_CTRL_Y     0x95
#define KEY_CTRL_F     0x96
#define KEY_CTRL_A     0x97
#define KEY_ALT_SPACE  0x98

typedef struct {
    uint16_t code;      /* ASCII (1..127) or KEY_* constant (>= 0x80) */
    uint8_t  shift;
    uint8_t  ctrl;
    uint8_t  alt;
} KeyEvent;

void keyboard_init(void);
void keyboard_process_scancode(uint8_t scancode);
int keyboard_has_key(void);
char keyboard_get_char(void);
int keyboard_get_event(KeyEvent* ev);

#endif
