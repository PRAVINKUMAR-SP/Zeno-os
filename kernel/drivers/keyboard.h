#ifndef ZENO_KEYBOARD_H
#define ZENO_KEYBOARD_H

#include <stdint.h>

void keyboard_init(void);
char keyboard_get_char(void);
int keyboard_has_key(void);

#endif
