#ifndef ZENO_TASK_H
#define ZENO_TASK_H

#include <stdint.h>
#include <stddef.h>

#define MAX_TASKS 32

typedef enum {
    TASK_UNUSED = 0,
    TASK_READY,
    TASK_RUNNING,
    TASK_SLEEPING,
    TASK_TERMINATED
} TaskState;

typedef struct {
    uint32_t  pid;
    char      name[32];
    TaskState state;
    int       priority;
    uint64_t  cpu_ticks;
    uint32_t  cpu_usage_pct;
    size_t    mem_bytes;
    uint64_t  stack_base;
    uint64_t  rsp;
} Task;

void        task_init(void);
int         task_create(const char* name, int priority, size_t mem_bytes);
void        task_yield(void);
void        task_tick(uint64_t ms);
int         task_kill(uint32_t pid);
int         task_get_count(void);
const Task* task_get_by_index(int idx);
const Task* task_get_by_pid(uint32_t pid);
const Task* task_get_current(void);

#endif /* ZENO_TASK_H */
