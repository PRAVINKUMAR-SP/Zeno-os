#include "task.h"
#include "../lib/kstring.h"

static Task g_tasks[MAX_TASKS];
static int g_current_task_idx = 0;
static uint32_t g_next_pid = 1;
static uint64_t g_last_tick_ms = 0;

void task_init(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        g_tasks[i].pid = 0;
        g_tasks[i].state = TASK_UNUSED;
    }

    /* Initialize Task 0: Kernel Idle & Hardware Dispatch */
    g_tasks[0].pid = 0;
    k_strcpy(g_tasks[0].name, "kernel_core", 32);
    g_tasks[0].state = TASK_RUNNING;
    g_tasks[0].priority = 10;
    g_tasks[0].cpu_ticks = 1200;
    g_tasks[0].cpu_usage_pct = 2;
    g_tasks[0].mem_bytes = 256 * 1024;

    /* Native Sovereign OS Daemon Tasks */
    task_create("desktop_compositor", 8, 512 * 1024);
    task_create("vfs_journal", 5, 128 * 1024);
    task_create("audio_daemon", 4, 64 * 1024);
    task_create("net_e1000_dhcp", 6, 96 * 1024);
    task_create("zeno_ai_copilot", 7, 384 * 1024);
    task_create("usb_hub_monitor", 3, 64 * 1024);
}

int task_create(const char* name, int priority, size_t mem_bytes) {
    for (int i = 1; i < MAX_TASKS; i++) {
        if (g_tasks[i].state == TASK_UNUSED || g_tasks[i].state == TASK_TERMINATED) {
            g_tasks[i].pid = g_next_pid++;
            k_strcpy(g_tasks[i].name, name, 32);
            g_tasks[i].state = TASK_READY;
            g_tasks[i].priority = priority;
            g_tasks[i].cpu_ticks = 10;
            g_tasks[i].cpu_usage_pct = (uint32_t)(priority * 2);
            g_tasks[i].mem_bytes = mem_bytes;
            return (int)g_tasks[i].pid;
        }
    }
    return -1;
}

void task_yield(void) {
    int start = g_current_task_idx;
    for (int i = 1; i <= MAX_TASKS; i++) {
        int next = (start + i) % MAX_TASKS;
        if (g_tasks[next].state == TASK_READY || g_tasks[next].state == TASK_RUNNING) {
            if (g_tasks[g_current_task_idx].state == TASK_RUNNING) {
                g_tasks[g_current_task_idx].state = TASK_READY;
            }
            g_current_task_idx = next;
            g_tasks[next].state = TASK_RUNNING;
            break;
        }
    }
}

void task_tick(uint64_t ms) {
    if (g_tasks[g_current_task_idx].state == TASK_RUNNING) {
        g_tasks[g_current_task_idx].cpu_ticks++;
    }

    /* Recalculate CPU usage every 1000ms */
    if (ms - g_last_tick_ms >= 1000) {
        g_last_tick_ms = ms;
        uint64_t total = 0;
        for (int i = 0; i < MAX_TASKS; i++) {
            if (g_tasks[i].state != TASK_UNUSED && g_tasks[i].state != TASK_TERMINATED) {
                total += g_tasks[i].cpu_ticks;
            }
        }
        if (total > 0) {
            for (int i = 0; i < MAX_TASKS; i++) {
                if (g_tasks[i].state != TASK_UNUSED && g_tasks[i].state != TASK_TERMINATED) {
                    g_tasks[i].cpu_usage_pct = (uint32_t)((g_tasks[i].cpu_ticks * 100ULL) / total);
                }
            }
        }
    }
}

int task_kill(uint32_t pid) {
    if (pid == 0) return -1; /* Cannot kill core kernel */
    for (int i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].pid == pid && g_tasks[i].state != TASK_UNUSED) {
            g_tasks[i].state = TASK_TERMINATED;
            return 0;
        }
    }
    return -1;
}

int task_get_count(void) {
    int count = 0;
    for (int i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].state != TASK_UNUSED && g_tasks[i].state != TASK_TERMINATED) {
            count++;
        }
    }
    return count;
}

const Task* task_get_by_index(int idx) {
    int active = 0;
    for (int i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].state != TASK_UNUSED && g_tasks[i].state != TASK_TERMINATED) {
            if (active == idx) return &g_tasks[i];
            active++;
        }
    }
    return 0;
}

const Task* task_get_by_pid(uint32_t pid) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].pid == pid && g_tasks[i].state != TASK_UNUSED) {
            return &g_tasks[i];
        }
    }
    return 0;
}

const Task* task_get_current(void) {
    return &g_tasks[g_current_task_idx];
}
