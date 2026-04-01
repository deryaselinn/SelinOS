#include "mouse.h"
#include <stdint.h>
#include "keyboard.h" /* inb, outb */

/* GUI fare girdisini işleyen fonksiyon */
extern void gui_handle_mouse(int dx, int dy, int buttons);

static uint8_t mouse_cycle = 0;
static uint8_t mouse_byte[3];

/* ============================================================
 *  PS/2 FARE SÜRÜCÜSÜ v3.0 (Paket Senkronizasyonlu)
 *  Bug Fix: Bit 3 doğrulaması ile paket senkronizasyonu
 *  Bug Fix: Proper 9-bit sign extension (byte 0 sign bits)
 *  Bug Fix: Output buffer flushing during init
 *  Yenilik: Fare hız çarpanı (acceleration)
 * ============================================================ */

/* Mikro bekleme (PS/2 controller hazır olana kadar) */
static inline void mouse_wait(uint8_t a_type) {
    uint32_t timeout = 100000;
    if (a_type == 0) {
        /* OKUMA için bekle (output buffer full) */
        while(timeout--) {
            if((inb(0x64) & 1) == 1) return;
        }
    } else {
        /* YAZMA için bekle (input buffer empty) */
        while(timeout--) {
            if((inb(0x64) & 2) == 0) return;
        }
    }
}

static inline void mouse_write(uint8_t a_write) {
    mouse_wait(1);
    outb(0x64, 0xD4);
    mouse_wait(1);
    outb(0x60, a_write);
}

static inline uint8_t mouse_read(void) {
    mouse_wait(0);
    return inb(0x60);
}

/* Çıkış tamponunu temizle (kalan eski veri varsa at) */
static void mouse_flush(void) {
    uint32_t timeout = 1000;
    while ((inb(0x64) & 1) && timeout--) {
        inb(0x60);
    }
}

/* Fare Sürücüsü Başlatıcı (Initialize PS/2 Mouse) */
void mouse_install() {
    uint8_t status;
    
    /* 0. Çıkış tamponunu temizle (eski kalıntı veri varsa) */
    mouse_flush();
    
    /* 1. Fareyi Aux modunda uyandir */
    mouse_wait(1);
    outb(0x64, 0xA8);
    
    /* 2. Compaq Status Byte'i donanimdan iste */
    mouse_wait(1);
    outb(0x64, 0x20);
    mouse_wait(0);
    
    /* 3. Fare Kesmelerini Dinlemek icin IRQ12 aç (Bit 1 = 1) */
    status = inb(0x60) | 2; 
    
    /* 4. Değiştirilen Status'u karta geri yükle */
    mouse_wait(1);
    outb(0x64, 0x60);
    mouse_wait(1);
    outb(0x60, status);
    
    /* 5. Fareyi sıfırla */
    mouse_write(0xFF);
    mouse_read(); /* ACK (0xFA) */
    mouse_read(); /* Self-test result (0xAA) */
    mouse_read(); /* Mouse ID (0x00) */
    
    /* 6. Varsayılan ayarı yükle */
    mouse_write(0xF6);
    mouse_read(); /* ACK */
    
    /* 7. Veri akışını başlat */
    mouse_write(0xF4);
    mouse_read(); /* ACK */
    
    /* Cycle counter sıfırla */
    mouse_cycle = 0;
}

/* ============================================================
 *  FARE KESMESİ İŞLEYİCİ (IRQ12 ISR) - SENKRONIZE
 *  PS/2 Protokolü:
 *    Byte 0: Yovfl|Xovfl|Ysgn|Xsgn|Always1|Mid|Right|Left
 *    Byte 1: X hareket değeri
 *    Byte 2: Y hareket değeri
 * ============================================================ */
void mouse_handler(void) {
    uint8_t status = inb(0x64);
    
    /* Sinyal gerçekten PS/2 Fare'den mi geldi? (Bit 5 kontrolü) */
    if (!(status & 0x20)) return; 
    
    uint8_t data = inb(0x60);
    
    /* PAKET SENKRONİZASYONU:
     * Byte 0'ın bit 3'ü PS/2 protokolünde DAİMA 1 olmalıdır.
     * Eğer 0 ise, paketler kaymış demektir. Sıfırla ve doğru
     * ilk byte gelene kadar bekle. */
    if (mouse_cycle == 0) {
        if (!(data & 0x08)) {
            /* Senkronizasyon kaybı! Bu byte geçersiz, atla */
            return;
        }
    }
    
    mouse_byte[mouse_cycle] = data;
    mouse_cycle++;
    
    /* 3 byte toplandığında işle */
    if (mouse_cycle >= 3) {
        mouse_cycle = 0;
        
        /* Taşma kontrolü: X veya Y taşmışsa bu paketi atla */
        if (mouse_byte[0] & 0xC0) return;
        
        /* 9-bit işaretli değer oluştur (byte 0'daki sign bit'leri kullan) */
        int dx = (int)mouse_byte[1];
        int dy = (int)mouse_byte[2];
        
        /* X sign bit (byte 0, bit 4) */
        if (mouse_byte[0] & 0x10) {
            dx = dx - 256;  /* Negatif yap (9-bit two's complement) */
        }
        
        /* Y sign bit (byte 0, bit 5) */
        if (mouse_byte[0] & 0x20) {
            dy = dy - 256;  /* Negatif yap */
        }
        
        int buttons = mouse_byte[0] & 0x07; /* Left | Right | Middle */
        
        /* Fare hız çarpanı (acceleration): Hızlı hareketlerde daha fazla piksel */
        int abs_dx = dx < 0 ? -dx : dx;
        int abs_dy = dy < 0 ? -dy : dy;
        
        if (abs_dx > 5) dx = dx * 3 / 2;
        if (abs_dy > 5) dy = dy * 3 / 2;
        
        /* GUI motoruna gönder (Y ekseni ters — donanımda yukarı pozitif) */
        gui_handle_mouse(dx, -dy, buttons); 
    }
}
