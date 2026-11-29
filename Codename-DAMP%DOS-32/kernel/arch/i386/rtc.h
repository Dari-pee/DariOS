#ifndef ARCH_I386_RTC_H
#define ARCH_I386_RTC_H

#include <stdint.h>

struct rtc_time {
    uint8_t sec, min, hour, day, mon, year;   /* year = last two digits */
};

void rtc_read(struct rtc_time *t);

#endif