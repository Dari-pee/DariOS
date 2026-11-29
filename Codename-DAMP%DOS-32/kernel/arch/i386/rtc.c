#include <stdint.h>
#include <string.h>
#include "rtc.h"

extern uint8_t inb(uint16_t port);
extern void outb(uint16_t port, uint8_t data);

static uint8_t cmos_read(uint8_t reg)
{
    outb(0x70, reg);
    return inb(0x71);
}

static uint8_t bcd2bin(uint8_t v)
{
    return (v & 0x0F) + (v >> 4) * 10;
}

static void read_raw(struct rtc_time *t)
{
    while (cmos_read(0x0A) & 0x80) { }
    t->sec = cmos_read(0x00);
    t->min = cmos_read(0x02);
    t->hour = cmos_read(0x04);
    t->day = cmos_read(0x07);
    t->mon = cmos_read(0x08);
    t->year = cmos_read(0x09);
    /* TODO: min (0x02), hour (0x04), day (0x07), mon (0x08), year (0x09) */
}

void rtc_read(struct rtc_time *t)
{
    struct rtc_time a, b;

    read_raw(&a);
    do {
        b = a;
        read_raw(&a);
    } while (memcmp(&a, &b, sizeof a) != 0);

    uint8_t status_b = cmos_read(0x0B);
    if (!(status_b & 0x04)) {
        a.sec  = bcd2bin(a.sec);
        a.min  = bcd2bin(a.min);
        a.hour = bcd2bin(a.hour);
        a.day  = bcd2bin(a.day);
        a.mon  = bcd2bin(a.mon);
        a.year = bcd2bin(a.year);
    }

    *t = a;
}