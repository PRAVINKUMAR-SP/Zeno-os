#include "event_queue.h"

static InputEvent g_queue[EVENT_QUEUE_CAPACITY];
static volatile int g_head = 0;
static volatile int g_tail = 0;

void event_queue_init(void) {
    g_head = 0;
    g_tail = 0;
}

int event_queue_push(const InputEvent* ev) {
    if (!ev) return 0;

    /* Save and disable interrupts to prevent ISR race conditions */
    uint64_t rflags;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(rflags));

    int next_head = (g_head + 1) % EVENT_QUEUE_CAPACITY;
    if (next_head == g_tail) {
        /* Queue full: drop oldest event to keep latest input responsive */
        g_tail = (g_tail + 1) % EVENT_QUEUE_CAPACITY;
    }

    g_queue[g_head] = *ev;
    g_head = next_head;

    /* Restore interrupts */
    __asm__ volatile ("pushq %0; popfq" : : "r"(rflags));
    return 1;
}

int event_queue_pop(InputEvent* ev) {
    if (!ev) return 0;

    uint64_t rflags;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(rflags));

    if (g_head == g_tail) {
        __asm__ volatile ("pushq %0; popfq" : : "r"(rflags));
        return 0;
    }

    *ev = g_queue[g_tail];
    g_tail = (g_tail + 1) % EVENT_QUEUE_CAPACITY;

    __asm__ volatile ("pushq %0; popfq" : : "r"(rflags));
    return 1;
}

int event_queue_has_events(void) {
    return g_head != g_tail;
}
