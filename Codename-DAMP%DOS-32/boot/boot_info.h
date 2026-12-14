#ifndef BOOT_INFO_H
#define BOOT_INFO_H
#include <stdint.h>

#define BOOT_MAGIC 0x544F4F42u
#define BIF_A20       (1u << 0)
#define BIF_E820      (1u << 1)         /* map is from BIOS E820 (else synthesized) */
#define BIF_CPUID     (1u << 2)
#define BIF_LONGMODE  (1u << 3)         /* CPU supports 64-bit mode */
#define BIF_RAMTEST   (1u << 4) 

/* e820_entry.type */
#define E820_USABLE   1
#define E820_RESERVED 2
#define E820_ACPI_RECLAIM 3
#define E820_ACPI_NVS 4
#define E820_BAD      5

/* ramtest_status */
#define RAMTEST_NOT_RUN 0
#define RAMTEST_PASSED  1
#define RAMTEST_FAILED  2

struct e820_entry {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint32_t acpi_attr;
} __attribute__((packed));

struct boot_info {
    uint32_t magic;                  /* 0   */
    uint32_t version;                /* 4   */
    uint32_t boot_drive;             /* 8   */
    uint32_t flags;                  /* 12  */
    uint32_t mmap_count;             /* 16  */
    uint32_t mmap_addr;              /* 20  */
    uint32_t low_mem_kb;             /* 24  */
    uint32_t ext_1m_16m_kb;          /* 28  */
    uint32_t ext_above_16m_64k;      /* 32  */
    uint32_t total_usable_kb;        /* 36  */
    uint32_t ram_top;                /* 40  */
    uint32_t kernel_addr;            /* 44  */
    uint32_t kernel_sectors;         /* 48  */
    uint32_t ramtest_status;         /* 52  */
    uint32_t ramtest_kb;             /* 56  */
    uint32_t ramtest_fail_addr;      /* 60  */
    uint32_t ramtest_fail_expected;  /* 64  */
    uint32_t ramtest_fail_actual;    /* 68  */
    uint32_t cpuid_max_leaf;         /* 72  */
    char     cpu_vendor[12];         /* 76  */
    uint32_t cpu_features_edx;       /* 88  */
    uint32_t cpu_features_ecx;       /* 92  */
    uint32_t cpu_ext_features_edx;   /* 96  */
    uint32_t blob_addr;              /* 100 */
    uint32_t blob_size;              /* 104 */
} __attribute__((packed));

_Static_assert(sizeof(struct boot_info) == 108, "boot_info must match BI_SIZE in config.inc");

#endif
