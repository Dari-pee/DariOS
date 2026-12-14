#include <stdint.h>
#include "paging.h"

static uint32_t page_directory[1024] __attribute__((aligned(4096)));

void paging_init(void)
{
    /* 0x83 = present | writable | 4 MB page */
    for (uint32_t i = 0; i < 1024; i++)
        page_directory[i] = (i * 0x400000u) | 0x83;

    uint32_t cr4;
    __asm__ volatile ("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= 0x10;                                        /* PSE: allow 4 MB pages */
    __asm__ volatile ("mov %0, %%cr4" : : "r"(cr4));

    __asm__ volatile ("mov %0, %%cr3" : : "r"((uint32_t)page_directory));

    uint32_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u;                                 /* PG: turn paging on */
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0) : "memory");
}