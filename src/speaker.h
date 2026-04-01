#ifndef SPEAKER_H
#define SPEAKER_H

#include <stdint.h>

/* SelinOS PC Speaker Sürücüsü - Basit bip sesi */
void speaker_beep(uint32_t frequency);
void speaker_stop(void);
void speaker_play_boot(void);

#endif
