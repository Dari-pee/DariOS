#ifndef TASK_H
#define TASK_H

#include <stdint.h>

#define TASK_UNUSED  0
#define TASK_READY   1
#define TASK_RUNNING 2

#define MAX_TASKS 32

struct task *task_get(uint32_t pid);

struct task {
    uint32_t pid;
    uint32_t state;
    uint32_t parent_pid;
    uint32_t kernel_stack;
    uint32_t esp;
    uint32_t ebp;
};

int task_create(void);

#endif