#ifndef USYS_H
#define USYS_H

#include <stdint.h>

/* System call numbers (shared by the kernel and by programs) */
#define SYS_write    4      /* same number as Linux write() */
#define SYS_getkey   100
#define SYS_sleep_ms 101

static inline int syscall3(int num, int a, int b, int c)
{
    int ret;
    __asm__ volatile ("int $0x80"
                      : "=a"(ret)
                      : "a"(num), "b"(a), "c"(b), "d"(c)
                      : "memory");
    return ret;
}

static inline int sys_write(int fd, const void *buf, uint32_t count)
{
    return syscall3(SYS_write, fd, (int)buf, (int)count);
}

static inline int sys_getkey(void)
{
    return syscall3(SYS_getkey, 0, 0, 0);
}

static inline void sys_sleep_ms(uint32_t ms)
{
    syscall3(SYS_sleep_ms, (int)ms, 0, 0);
}

/* print a string literal: PRINT("hello\n"); */
#define PRINT(s) sys_write(1, s, sizeof(s) - 1)

#endif