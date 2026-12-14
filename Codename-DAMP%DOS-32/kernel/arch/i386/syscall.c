#include <stdint.h>
#include <stdio.h>
#include "syscall.h"
#include "usys.h"          /* shared SYS_* numbers */
#include "keyboard.h"
#include "timer.h"
#include "idt.h"

#define ENOSYS 38

/* Must match the push order in Int128Handler (lowest address first). */
struct syscall_regs {
    uint32_t ebx, ecx, edx, esi, edi, ebp;
    uint32_t orig_eax;             /* the -ENOSYS slot */
    uint32_t ds, es, fs, gs;
    uint32_t eax;                  /* syscall number on entry */
    uint32_t eip, cs, eflags;      /* pushed by the CPU (ring 0 -> ring 0) */
};

extern void Int128Handler(void);

static int do_write(int fd, const void *buf, uint32_t count)
{
    if ((fd != 1 && fd != 2) || (!buf && count))
        return -1;
    const unsigned char *bytes = (const unsigned char *)buf;
    for (uint32_t i = 0; i < count; i++)
        putchar(bytes[i]);
    return (int)count;
}

int dscic(struct syscall_regs *r)
{
    switch (r->eax) {
    case SYS_write:
        return do_write((int)r->ebx, (const void *)r->ecx, r->edx);
    case SYS_getkey:
        return (unsigned char)keyboard_getchar();
    case SYS_sleep_ms:
        timer_sleep_ms(r->ebx);
        return 0;
    default:
        return -ENOSYS;
    }
}

void syscall_init(void)
{
    idtsh(0x80, Int128Handler);
}