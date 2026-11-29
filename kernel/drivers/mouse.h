#ifndef ZENO_MOUSE_H
#define ZENO_MOUSE_H

#include <stdint.h>

typedef struct {
    int x;
    int y;
    int left_btn;
    int right_btn;
    int middle_btn;
} MouseState;

void mouse_init(int max_w, int max_h);
void mouse_process_byte(uint8_t data);
void mouse_set_position(int x, int y);
MouseState mouse_get_state(void);

#endif
