#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/* ============================================================
 *  SelinOS PIT (Programmable Interval Timer) Sürücüsü
 *  Donanım: Intel 8253/8254 PIT, Channel 0, IRQ0 (Int 32)
 *  Frekans: ~100Hz (her 10ms bir tick)
 * ============================================================ */

/* PIT Donanım Portları */
#define PIT_CHANNEL0  0x40
#define PIT_COMMAND   0x43
#define PIT_FREQUENCY 1193182  /* PIT'in dahili osilatör frekansı (Hz) */
#define TIMER_HZ      100     /* İstediğimiz kesinti frekansı */

/* Timer API */
void timer_install(void);         /* PIT'i başlat */
void timer_handler(void);        /* IRQ0 kesinti işleyici (sys.s çağırır) */
uint32_t timer_get_ticks(void);  /* Toplam tick sayısı */
uint32_t timer_get_seconds(void); /* Uptime (saniye) */

#endif
