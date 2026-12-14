#include "ff.h"
#include "diskio.h"
#include "usb_msc.h"
#include <string.h>

extern int ata_read_sectors(uint8_t drive, uint32_t lba, uint8_t count, void *buffer);
extern int ata_write_sectors(uint8_t drive, uint32_t lba, uint8_t count, const void *buffer);

#define SECTOR_SIZE 512u

static uint8_t *ramdisk_base;
static uint32_t ramdisk_sectors;

void ramdisk_init(void *base, uint32_t size)
{
    ramdisk_base = (uint8_t *)base;
    ramdisk_sectors = base ? size / SECTOR_SIZE : 0;
}

static int valid_transfer(BYTE *buffer, LBA_t sector, UINT count)
{
    return buffer && count && count <= 255 &&
           (LBA_t)(uint32_t)sector == sector;
}

DSTATUS disk_initialize(BYTE pdrv)
{
    if (pdrv == 0)
        return ramdisk_base ? 0 : STA_NOINIT;
    if (pdrv == 1)
        return 0; /* ATA slave; availability is checked by the transfer. */
    if (pdrv == 2 && usb_msc_present())
        return 0;
    return STA_NOINIT;
}

DSTATUS disk_status(BYTE pdrv)
{
    return disk_initialize(pdrv);
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    if (!valid_transfer(buff, sector, count))
        return RES_PARERR;

    if (pdrv == 0 && ramdisk_base) {
        uint32_t lba = (uint32_t)sector;
        if (lba > ramdisk_sectors || count > ramdisk_sectors - lba)
            return RES_PARERR;
        memcpy(buff, ramdisk_base + lba * SECTOR_SIZE, count * SECTOR_SIZE);
        return RES_OK;
    }

    if (pdrv < 2)
        return ata_read_sectors(pdrv, (uint32_t)sector, (uint8_t)count, buff) == 0
            ? RES_OK : RES_ERROR;
    if (pdrv == 2 && usb_msc_present())
        return usb_msc_read((uint32_t)sector, (uint8_t)count, buff) == 0
            ? RES_OK : RES_ERROR;
    return RES_PARERR;
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
    if (!buff || !count || count > 255 || (LBA_t)(uint32_t)sector != sector)
        return RES_PARERR;

    if (pdrv == 0 && ramdisk_base) {
        uint32_t lba = (uint32_t)sector;
        if (lba > ramdisk_sectors || count > ramdisk_sectors - lba)
            return RES_PARERR;
        memcpy(ramdisk_base + lba * SECTOR_SIZE, buff, count * SECTOR_SIZE);
        return RES_OK;
    }

    if (pdrv < 2)
        return ata_write_sectors(pdrv, (uint32_t)sector, (uint8_t)count, buff) == 0
            ? RES_OK : RES_ERROR;
    if (pdrv == 2 && usb_msc_present())
        return usb_msc_write((uint32_t)sector, (uint8_t)count, buff) == 0
            ? RES_OK : RES_ERROR;
    return RES_PARERR;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    if (pdrv > 2)
        return RES_PARERR;

    switch (cmd) {
    case CTRL_SYNC:
        return RES_OK;
    case GET_SECTOR_COUNT:
        if (!buff)
            return RES_PARERR;
        if (pdrv == 0 && ramdisk_base) {
            *(LBA_t *)buff = ramdisk_sectors;
            return RES_OK;
        }
        return RES_PARERR; /* ATA and USB capacity reporting is not implemented yet. */
    case GET_SECTOR_SIZE:
        if (!buff)
            return RES_PARERR;
        *(WORD *)buff = SECTOR_SIZE;
        return RES_OK;
    case GET_BLOCK_SIZE:
        if (!buff)
            return RES_PARERR;
        *(DWORD *)buff = 1;
        return RES_OK;
    default:
        return RES_PARERR;
    }
}
