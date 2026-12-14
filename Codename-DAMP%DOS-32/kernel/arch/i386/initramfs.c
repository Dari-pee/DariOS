#include <stdio.h>
#include <string.h>
#include "ff.h"
#include "diskio.h"
#include "cpio.h"
#include "initramfs.h"

#define DRIVE_PREFIX "0:/"
#define PATH_MAX_LEN 128

static FATFS ram_fs;
static BYTE  mkfs_work[4096];

int initramfs_format(void *ram_base, uint32_t ram_size)
{
    if (!ram_base || ram_size < 128u * 512u)
        return FR_MKFS_ABORTED;

    /* Point drive 0: at the new memory, then lay a fresh FAT12 volume on it.
     * FM_SFD = no partition table, like the image you used before. */
    ramdisk_init(ram_base, ram_size);

    MKFS_PARM opt;
    memset(&opt, 0, sizeof opt);
    opt.fmt   = FM_FAT | FM_SFD;
    opt.n_fat = 1;

    FRESULT r = f_mkfs("0:", &opt, mkfs_work, sizeof mkfs_work);
    if (r != FR_OK)
        return (int)r;
    return (int)f_mount(&ram_fs, "0:", 1);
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

/* Create every missing parent directory of "0:/a/b/file" ("0:/a", "0:/a/b"). */
static FRESULT make_parents(char *path)
{
    for (char *p = path + sizeof(DRIVE_PREFIX) - 1; *p; p++) {
        if (*p != '/')
            continue;
        *p = '\0';
        FRESULT r = f_mkdir(path);
        *p = '/';
        if (r != FR_OK && r != FR_EXIST)
            return r;
    }
    return FR_OK;
}

int initramfs_unpack(const void *cpio, uint32_t cpio_size,
                     struct initramfs_stats *st)
{
    struct initramfs_stats local;
    struct cpio_entry e;
    uint32_t off = 0;
    char path[PATH_MAX_LEN];
    int rc;

    if (!st)
        st = &local;
    memset(st, 0, sizeof *st);

    while ((rc = cpio_next(cpio, cpio_size, &off, &e)) == 1) {
        const char *name = skip_prefix(e.name);
        size_t len = strlen(name);

        if (len == 0 || (len == 1 && name[0] == '.'))
            continue;                               /* archive root */

        if (len + sizeof(DRIVE_PREFIX) > sizeof path) {
            printf("initramfs: path too long: %s\n", name);
            st->failed++;
            continue;
        }
        memcpy(path, DRIVE_PREFIX, sizeof(DRIVE_PREFIX) - 1);
        memcpy(path + sizeof(DRIVE_PREFIX) - 1, name, len + 1);
        while (path[strlen(path) - 1] == '/')       /* "dir/" -> "dir" */
            path[strlen(path) - 1] = '\0';

        uint32_t type = e.mode & CPIO_S_IFMT;
        FRESULT r = make_parents(path);

        if (r == FR_OK && type == CPIO_S_IFDIR) {
            r = f_mkdir(path);
            if (r == FR_EXIST)
                r = FR_OK;
            else if (r == FR_OK)
                st->dirs++;
        } else if (r == FR_OK && type == CPIO_S_IFREG) {
            FIL f;
            r = f_open(&f, path, FA_WRITE | FA_CREATE_ALWAYS);
            if (r == FR_OK) {
                UINT written = 0;
                if (e.size)
                    r = f_write(&f, e.data, e.size, &written);
                FRESULT cr = f_close(&f);
                if (r == FR_OK && written != e.size)
                    r = FR_DENIED;                  /* volume full */
                if (r == FR_OK)
                    r = cr;
                if (r == FR_OK) {
                    st->files++;
                    st->bytes += e.size;
                }
            }
        } else if (r == FR_OK) {
            st->skipped++;                          /* symlink, device, ... */
            continue;
        }

        if (r != FR_OK) {
            printf("initramfs: cannot create %s (FatFs error %d)\n", path, (int)r);
            st->failed++;
        }
    }

    if (rc < 0) {
        printf("initramfs: archive is corrupt or truncated\n");
        return -1;
    }
    return 0;
}
