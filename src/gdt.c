#include <stdint.h>
#include "gdt.h"

/* GDT Tablomuz (3 elemanli: Null, Code Segment, Data Segment) */
struct gdt_entry gdt[3];
struct gdt_ptr gp;

/* GDT içerisindeki x86 yapisina uygun 64-bitlik (8 byte) segmentleri tanımlar */
void gdt_set_gate(int num, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
    gdt[num].base_low = (base & 0xFFFF);
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high = (base >> 24) & 0xFF;

    gdt[num].limit_low = (limit & 0xFFFF);
    gdt[num].granularity = ((limit >> 16) & 0x0F);

    gdt[num].granularity |= (gran & 0xF0);
    gdt[num].access = access;
}

/* 
 * Sistemin baslangıcinda belleği bölümlendirir (Flat Memory Model).
 * Çagrildiginda fiziksel belleğin tamami kernelin kullanimina açilir.
 * Not: gdt_flush fonksiyonu Assembly olarak idt.s klasorunde yazilmalidir.
 */
extern void gdt_flush();

void gdt_install(void) {
    /* GDT poiterimizi ayarliyoruz */
    gp.limit = (sizeof(struct gdt_entry) * 3) - 1;
    gp.base = (uint32_t)&gdt;

    /* 
     * 0. Segment: Standardin geregi her zaman NULL (0) olmalidir. 
     * Eger yanlislikla gdt bozuk okunursa islemci bunu anlasin diye.
     */
    gdt_set_gate(0, 0, 0, 0, 0);

    /* 
     * 1. Segment: Kernel Kernel Kod (Code) Bölümü
     * Base: 0, Limit: 4GB, Erisim izni: İcracı ve Okunabilir (0x9A), Gran: 0xCF.
     */
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);

    /* 
     * 2. Segment: Kernel Veri (Data) Bölümü
     * Base: 0, Limit: 4GB, Erisim izni: Yazilabilir (0x92), Gran: 0xCF.
     */
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);

    /* İslemciye yeni bellek haritamizi yüklemesini soyle (Assembly func.) */
    gdt_flush();
}
