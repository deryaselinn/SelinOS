#include "speaker.h"
#include "io.h"
#include "timer.h"

/* ============================================================
 *  SelinOS PC SPEAKER SÜRÜCÜSÜ
 *  Intel 8254 PIT Channel 2 üzerinden basit ses üretimi
 * ============================================================ */

#define PIT_HZ 1193182

/* Belirli frekansta ses çalmaya başla */
void speaker_beep(uint32_t frequency) {
    if (frequency == 0) return;
    
    uint16_t divisor = PIT_HZ / frequency;
    
    /* PIT Channel 2'yi programla */
    outb(0x43, 0xB6);  /* Channel 2, access LSB/MSB, Mode 3 */
    outb(0x42, (uint8_t)(divisor & 0xFF));
    outb(0x42, (uint8_t)((divisor >> 8) & 0xFF));
    
    /* Speaker'ı aç (Port 0x61, Bit 0 ve 1) */
    uint8_t tmp = inb(0x61);
    if ((tmp & 3) != 3) {
        outb(0x61, tmp | 3);
    }
}

/* Sesi kes */
void speaker_stop(void) {
    uint8_t tmp = inb(0x61);
    outb(0x61, tmp & 0xFC);
}

/* Boot sesi (iki tonlu kısa melodi) */
void speaker_play_boot(void) {
    /* Basit bir bekleme ile iki ton çal */
    speaker_beep(880);   /* A5 nota */
    /* Küçük bekleme (busy-wait) */
    for (volatile int i = 0; i < 500000; i++);
    speaker_beep(1320);  /* E6 nota */
    for (volatile int i = 0; i < 500000; i++);
    speaker_stop();
}
