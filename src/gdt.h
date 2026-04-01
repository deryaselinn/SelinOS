#ifndef GDT_H
#define GDT_H

#include <stdint.h>

/* 
 * GDT Bellek Haritasında kullanilan donanım tanımlayıcı (Descriptor) yapısı. 
 * x86 islemcinin segmentleri nerede bulacağını belirler (Max: 8 byte).
 * attribute((packed)) = C derleyicisinin hafıza hizalaması (padding) yapmesini onler
 * Eger onlenmezse islemci segmentleri yanlıs okur.
 */
struct gdt_entry {
    uint16_t limit_low;       /* Baslangıc Limiti: 0-15 */
    uint16_t base_low;        /* Baslangıc Adresi: 0-15 */
    uint8_t  base_middle;     /* Ota Adres: 16-23 */
    uint8_t  access;          /* Erisim İzni (Sadece Okunabilir vb.) */
    uint8_t  granularity;     /* Boyut Limiti (GB vs MB) */
    uint8_t  base_high;       /* Bitis Adresi: 24-31 */
} __attribute__((packed));

/* GDT (Global Descriptor Table) Bellek Gostericisi (Pointer). */
struct gdt_ptr {
    uint16_t limit;           /* Tablonun son bytesi. */
    uint32_t base;            /* Tablonun bellek baslangıc adresi. */
} __attribute__((packed));

/* Sistemin baslatilmasinda çagirilacak fonksiyonlar */
void gdt_install(void);

#endif
