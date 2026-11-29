#ifndef ZENO_INPUT_H
#define ZENO_INPUT_H

#include <stdint.h>
#include "event_queue.h"
#include "keyboard.h"
#include "mouse.h"

void input_init(int max_w, int max_h);
void input_poll(void);
int  input_get_event(InputEvent *event);
void input_push_event(const InputEvent *event);
int  input_has_hardware_mouse(void);

#endif /* ZENO_INPUT_H */
