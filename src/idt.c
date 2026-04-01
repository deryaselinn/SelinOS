#include "idt.h"
#include "io.h"

/* 256 adet Interrupt Gate */
struct idt_entry idt[256];
struct idt_ptr idtp;

/* Assembly ISR'ler */
extern void idt_load();
extern void irq0_timer();
extern void irq1_kb();
extern void irq12_mouse();

/* IDT slot'una handler bağla */
void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_low = (base & 0xFFFF);
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].sel = sel;
    idt[num].always0 = 0;
    idt[num].flags = flags;
}

/* IDT kurulumu ve PIC remapping */
void idt_install() {
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base = (uint32_t)&idt;

    /* PIC Yeniden Haritalaması (IRQ'ları Int 32-47'ye kaydır) */
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20); /* Master PIC offset: Int 32 */
    outb(0xA1, 0x28); /* Slave PIC offset: Int 40 */
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    
    /* PIC Maskeleri:
     * Master PIC (0x21): 
     *   IRQ0 (Timer)    = AÇIK (bit 0 = 0)
     *   IRQ1 (Keyboard) = AÇIK (bit 1 = 0)
     *   IRQ2 (Cascade)  = AÇIK (bit 2 = 0)
     *   IRQ3-7           = KAPALI
     *   Mask = 11111000 = 0xF8
     *
     * Slave PIC (0xA1):
     *   IRQ12 (Mouse)   = AÇIK (bit 4 = 0)
     *   Diğerleri        = KAPALI
     *   Mask = 11101111 = 0xEF
     */
    outb(0x21, 0xF8);
    outb(0xA1, 0xEF);

    /* ISR Bağlama */
    idt_set_gate(32, (uint32_t)irq0_timer, 0x08, 0x8E);  /* IRQ0: Timer */
    idt_set_gate(33, (uint32_t)irq1_kb, 0x08, 0x8E);     /* IRQ1: Keyboard */
    idt_set_gate(44, (uint32_t)irq12_mouse, 0x08, 0x8E);  /* IRQ12: Mouse */

    idt_load();
}
