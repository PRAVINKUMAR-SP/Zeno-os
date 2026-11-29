#ifndef ZENO_EVENT_QUEUE_H
#define ZENO_EVENT_QUEUE_H

#include <stdint.h>

typedef enum {
    INPUT_KEY_DOWN,
    INPUT_KEY_UP,
    INPUT_POINTER_MOVE,
    INPUT_BUTTON_DOWN,
    INPUT_BUTTON_UP,
    INPUT_SCROLL
} InputEventType;

typedef struct {
    InputEventType type;
    int32_t x;
    int32_t y;
    int32_t delta_x;
    int32_t delta_y;
    uint32_t key;
    uint32_t buttons; /* Bit 0: Left, Bit 1: Right, Bit 2: Middle */
} InputEvent;

#define EVENT_QUEUE_CAPACITY 256

void event_queue_init(void);
int  event_queue_push(const InputEvent* ev);
int  event_queue_pop(InputEvent* ev);
int  event_queue_has_events(void);

#endif /* ZENO_EVENT_QUEUE_H */
