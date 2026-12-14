#include <stdint.h>
#include "task.h"

#define TASK_UNUSED  0
#define TASK_READY   1
#define TASK_RUNNING 2

struct task {
    uint32_t pid;
    uint32_t state;
    uint32_t parent_pid;
    uint32_t kernel_stack;
    uint32_t esp;
    uint32_t ebp;
};

static struct task tasks[MAX_TASKS];
static uint32_t next_pid = 1;

struct task *task_get(uint32_t pid)
{
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].pid == pid &&
            tasks[i].state != TASK_UNUSED) {
            return &tasks[i];
        }
    }

    return 0;
}

int task_create(void)
{
    for (int i = 0; i < 32; i++) {
        if (tasks[i].state == TASK_UNUSED) {
            tasks[i].pid = next_pid++;
            tasks[i].state = TASK_READY;
            tasks[i].parent_pid = 0;
            tasks[i].kernel_stack = 0;
            tasks[i].esp = 0;
            tasks[i].ebp = 0;

            return (int)tasks[i].pid;
        }
    }

    return -1;
}