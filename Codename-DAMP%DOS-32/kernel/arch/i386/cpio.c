#include <string.h>
#include "cpio.h"

#define NEWC_HEADER_SIZE 110u

/* Field layout of a newc header: 6 magic bytes, then 13 fields of 8 ASCII hex digits. */
enum {
    F_INO, F_MODE, F_UID, F_GID, F_NLINK, F_MTIME, F_FILESIZE,
    F_DEVMAJOR, F_DEVMINOR, F_RDEVMAJOR, F_RDEVMINOR, F_NAMESIZE, F_CHECK
};

static int parse_field(const char *hdr, int index, uint32_t *out)
{
    const char *p = hdr + 6 + index * 8;
    uint32_t v = 0;
    for (int i = 0; i < 8; i++) {
        char c = p[i];
        uint32_t d;
        if (c >= '0' && c <= '9')       d = (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f')  d = (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')  d = (uint32_t)(c - 'A' + 10);
        else return 0;
        v = (v << 4) | d;
    }
    *out = v;
    return 1;
}

static uint64_t align4(uint64_t x)
{
    return (x + 3u) & ~(uint64_t)3u;
}

int cpio_valid(const void *base, uint32_t size)
{
    const char *p = (const char *)base;
    if (!p || size < NEWC_HEADER_SIZE)
        return 0;
    return memcmp(p, "070701", 6) == 0 || memcmp(p, "070702", 6) == 0;
}

int cpio_next(const void *base, uint32_t size, uint32_t *offset,
              struct cpio_entry *out)
{
    const uint8_t *buf = (const uint8_t *)base;
    uint64_t off = *offset;

    if (off == size)
        return 0;                                   /* ended without a trailer */
    if (off > size || size - off < NEWC_HEADER_SIZE)
        return -1;

    const char *hdr = (const char *)(buf + off);
    if (memcmp(hdr, "070701", 6) != 0 && memcmp(hdr, "070702", 6) != 0)
        return -1;

    uint32_t mode, filesize, namesize;
    if (!parse_field(hdr, F_MODE, &mode) ||
        !parse_field(hdr, F_FILESIZE, &filesize) ||
        !parse_field(hdr, F_NAMESIZE, &namesize))
        return -1;

    /* namesize counts the terminating NUL, so it is at least 1. */
    if (namesize == 0)
        return -1;

    uint64_t name_off = off + NEWC_HEADER_SIZE;
    uint64_t name_end = name_off + namesize;
    if (name_end > size)
        return -1;

    const char *name = (const char *)(buf + name_off);
    if (name[namesize - 1] != '\0')
        return -1;

    if (strcmp(name, "TRAILER!!!") == 0) {
        *offset = size;
        return 0;
    }

    /* File data starts at the next 4-byte boundary after header + name,
     * measured from the start of the archive. */
    uint64_t data_off = align4(name_end);
    uint64_t data_end = data_off + filesize;
    if (data_end > size)
        return -1;

    out->name = name;
    out->data = buf + data_off;
    out->size = filesize;
    out->mode = mode;

    uint64_t next = align4(data_end);
    *offset = next > size ? size : (uint32_t)next;  /* last entry may lack padding */
    return 1;
}

static const char *skip_prefix(const char *s)
{
    for (;;) {
        if (s[0] == '/')
            s++;
        else if (s[0] == '.' && s[1] == '/')
            s += 2;
        else
            return s;
    }
}

int cpio_find(const void *base, uint32_t size, const char *path,
              struct cpio_entry *out)
{
    const char *want = skip_prefix(path);
    uint32_t off = 0;
    struct cpio_entry e;

    while (cpio_next(base, size, &off, &e) == 1) {
        if ((e.mode & CPIO_S_IFMT) != CPIO_S_IFREG)
            continue;
        if (strcmp(skip_prefix(e.name), want) == 0) {
            *out = e;
            return 1;
        }
    }
    return 0;
}
