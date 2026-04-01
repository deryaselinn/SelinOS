#include "timer.h"
#include "io.h"

/* ============================================================
 *  SelinOS PIT Timer Sürücüsü
 *  Donanım zamanlayıcısı - Oyun hızı, animasyonlar, uptime vs.
 * ============================================================ */

static volatile uint32_t ticks = 0;

/* IRQ0 kesinti işleyici (sys.s'den çağrılır, her 10ms) */
void timer_handler(void) {
    ticks++;
}

/* Toplam tick sayısını döndür (her tick = 10ms) */
uint32_t timer_get_ticks(void) {
    return ticks;
}

/* Uptime saniye cinsinden */
uint32_t timer_get_seconds(void) {
    return ticks / TIMER_HZ;
}

/* PIT Channel 0'ı 100Hz olarak programla */
void timer_install(void) {
    /* Bölücü değeri hesapla: 1193182 / 100 = 11931 */
    uint16_t divisor = PIT_FREQUENCY / TIMER_HZ;
    
    /* PIT komut kaydına yaz:
     * Bit 7-6: 00 = Channel 0
     * Bit 5-4: 11 = Access mode (LSB/MSB)
     * Bit 3-1: 011 = Mode 3 (Square Wave Generator)
     * Bit 0:   0 = 16-bit binary */
    outb(PIT_COMMAND, 0x36);
    
    /* Bölücünün alt ve üst byte'larını gönder */
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));        /* LSB */
    outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF)); /* MSB */
}
