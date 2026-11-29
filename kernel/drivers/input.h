#ifndef ZENO_INPUT_H
#define ZENO_INPUT_H

#include <stdint.h>
#include "keyboard.h"
#include "mouse.h"

void input_init(int max_w, int max_h);
void input_poll_hardware(void);

#endif /* ZENO_INPUT_H */
