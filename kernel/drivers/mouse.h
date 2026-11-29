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
MouseState mouse_get_state(void);

#endif
