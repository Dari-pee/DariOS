#ifndef INITRAMFS_H
#define INITRAMFS_H

#include <stdint.h>

struct initramfs_stats {
    uint32_t files;      /* regular files written                       */
    uint32_t dirs;       /* directories created                         */
    uint32_t bytes;      /* total file bytes written                    */
    uint32_t skipped;    /* symlinks, devices, ... (not supported)      */
    uint32_t failed;     /* entries FatFs refused (bad 8.3 name, full)  */
};

/*
 * Turn the memory at ram_base into an empty, writable FAT12 volume and mount
 * it as drive "0:". ram_base must be 4 KiB aligned and ram_size a multiple of
 * 512 (at least 128 sectors). Returns 0 on success, otherwise a FatFs error.
 */
int initramfs_format(void *ram_base, uint32_t ram_size);

/*
 * Unpack a cpio archive into the volume mounted as "0:" (format it first).
 * Returns 0 on success, -1 if the archive is corrupt (entries before the
 * damage are still unpacked). Individual entries FatFs refuses are counted
 * in st->failed and reported with printf.
 */
int initramfs_unpack(const void *cpio, uint32_t cpio_size,
                     struct initramfs_stats *st);

#endif
