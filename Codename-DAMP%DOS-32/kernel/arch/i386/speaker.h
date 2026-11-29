#ifndef ARCH_I386_SPEAKER_H
#define ARCH_I386_SPEAKER_H

#include <stdint.h>

void speaker_on(uint32_t freq);
void speaker_off(void);
void speaker_beep(uint32_t freq, uint32_t ms);

#endif