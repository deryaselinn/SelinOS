#include "cmos.h"
#include "io.h"

/* CMOS (BCD Format) verisini Normal Sayiya (Decimal) ceviren C algoritmasi */
static uint8_t bcd_to_decimal(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

/* CMOS çipinin güncelleme sırasında olup olmadığını kontrol et */
static int cmos_is_updating(void) {
    outb(CMOS_ADDR, 0x0A);
    return (inb(CMOS_DATA) & 0x80);
}

/* Anakart üzerindeki CMOS çiplerinden Zaman Bilgisini Güvenli Şekilde Çeken Fonksiyon */
void cmos_read_rtc(struct rtc_time* time) {
    /* UIP (Update In Progress) bitinin düşmesini bekle.
     * CMOS her saniye ~248μs boyunca güncelleme yapar.
     * Bu süre zarfında okuma yapılırsa bozuk veri gelir! */
    uint32_t timeout = 10000;
    while (cmos_is_updating() && timeout--) {
        /* Bekle */
    }
    
    /* 1. Saniye Oku */
    outb(CMOS_ADDR, 0x00);
    time->second = bcd_to_decimal(inb(CMOS_DATA));
    
    /* 2. Dakika Oku */
    outb(CMOS_ADDR, 0x02);
    time->minute = bcd_to_decimal(inb(CMOS_DATA));
    
    /* 3. Saat Oku */
    outb(CMOS_ADDR, 0x04);
    time->hour = bcd_to_decimal(inb(CMOS_DATA));
    
    /* 4. Gün Oku */
    outb(CMOS_ADDR, 0x07);
    time->day = bcd_to_decimal(inb(CMOS_DATA));
    
    /* 5. Ay Oku */
    outb(CMOS_ADDR, 0x08);
    time->month = bcd_to_decimal(inb(CMOS_DATA));
    
    /* 6. Yıl Oku (2 basamaklı, 2000+ eklenir) */
    outb(CMOS_ADDR, 0x09);
    time->year = bcd_to_decimal(inb(CMOS_DATA)) + 2000;
    
    /* Saat Dilimi Ayari (UTC+3 Türkiye) */
    time->hour = (time->hour + 3) % 24;
}
