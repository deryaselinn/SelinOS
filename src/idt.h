#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* Kesme Kapısı (Interrupt Gate) Yapisı: IDT icerisindeki 8-byte'lik yapilar */
struct idt_entry {
    uint16_t base_low;        /* İsleyici (Handler) fonksiyonunun dusuk 16 biti (Adres) */
    uint16_t sel;             /* Kernel Kod Segmentinin GDT secicisi (Bizim GDT.c'de ayarladigimiz) */
    uint8_t  always0;         /* Daima 0 olmak zorunda */
    uint8_t  flags;           /* Bayraklar (Ornegin Korumali mod, erisim yetkileri) */
    uint16_t base_high;       /* İsleyici (Handler) fonksiyonunun yuksek 16 biti (Adres) */
} __attribute__((packed));

/* İşlemciye (CPU) idt adresimizi belirtecek pointer (LIDT assembly komutu icin) */
struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

/* Sistem genelinden ulasilabilir IDT kurulum fonksiyonu */
void idt_install(void);

#endif
