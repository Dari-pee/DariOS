#ifndef CPIO_H
#define CPIO_H

#include <stdint.h>

/*
 * Read-only parser for cpio "newc" archives (magic "070701", or "070702" for
 * the CRC flavour, which has the same layout). Nothing is copied: entries
 * point straight into the archive in memory.
 *
 * Build the archive with tools/mkcpio.py, or on Linux with
 *     (cd initrd && find . | cpio -o -H newc) > init.cpio
 */

#define CPIO_S_IFMT   0170000u
#define CPIO_S_IFDIR  0040000u
#define CPIO_S_IFREG  0100000u
#define CPIO_S_IFLNK  0120000u

struct cpio_entry {
    const char    *name;      /* NUL-terminated path inside the archive */
    const uint8_t *data;      /* file contents (not NUL-terminated)     */
    uint32_t       size;      /* length of data in bytes                */
    uint32_t       mode;      /* st_mode: type bits | permission bits   */
};

/* Non-zero if the buffer starts with a newc header. */
int cpio_valid(const void *base, uint32_t size);

/*
 * Iterate over the archive. Start with *offset = 0.
 * Returns  1  and fills *out for the next entry,
 *          0  at the end of the archive (TRAILER!!! or clean end of data),
 *         -1  if the archive is corrupt or truncated.
 */
int cpio_next(const void *base, uint32_t size, uint32_t *offset,
              struct cpio_entry *out);

/* Look up a regular file by path. A leading "/" or "./" is ignored. */
int cpio_find(const void *base, uint32_t size, const char *path,
              struct cpio_entry *out);

#endif
