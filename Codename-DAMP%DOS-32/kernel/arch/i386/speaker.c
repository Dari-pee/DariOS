#include "timer.h"

extern uint8_t inb(uint16_t port);
extern void outb(uint16_t port, uint8_t data);

void speaker_on(uint32_t freq)
{
    if (freq < 20) return;

    uint32_t divisor = 1193180/ freq;

    outb(0x43, 0xB6);                      /* tell the PIT: channel 2, square wave */
    outb(0x42, divisor & 0xFF);            /* low byte  */
    outb(0x42, divisor >> 8);                      /* high byte */

    uint8_t tmp = inb(0x61);
    outb(0x61, tmp | 0x03);                /* set bits 0 and 1 */
}

void speaker_off(void)
{
    outb(0x61, inb(0x61) & 0xFC);
}

void speaker_beep(uint32_t freq, uint32_t ms)
{
    speaker_on(freq);
    timer_sleep_ms(ms);
    speaker_off();
}