/*
 * SelinOS - System Loading Handlers (Assembly)
 * Rapor (Bölüm 5): CPU'ya GDT, IDT ve Kesinti (IRQ) komutlarini isleyen cekirdek katmani.
 * v3.0: Timer IRQ0 eklendi
 */

/* 
 * 1. GDT FLUSH
 */
.global gdt_flush
.extern gp
gdt_flush:
    lgdt gp

    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    ljmp $0x08, $flush_cs
flush_cs:
    ret


/*
 * 2. IDT LOAD
 */
.global idt_load
.extern idtp
idt_load:
    lidt idtp
    ret


/*
 * 3. TIMER KESİNTİSİ (IRQ0 - Int 32)
 * PIT donanımından her 10ms'de bir tetiklenir.
 */
.global irq0_timer
.extern timer_handler
irq0_timer:
    pusha
    cld
    call timer_handler
    /* Master PIC'e EOI sinyali */
    mov $0x20, %al
    out %al, $0x20
    popa
    iret


/*
 * 4. KLAVYE KESİNTİSİ (IRQ1 - Int 33)
 */
.global irq1_kb
.extern keyboard_handler
irq1_kb:
    pusha
    cld
    call keyboard_handler
    mov $0x20, %al
    out %al, $0x20
    popa
    iret


/*
 * 5. FARE KESİNTİSİ (IRQ12 - Int 44)
 */
.global irq12_mouse
.extern mouse_handler
irq12_mouse:
    pusha
    cld
    call mouse_handler
    /* Hem Slave hem Master PIC'e EOI sinyali */
    movb $0x20, %al
    outb %al, $0xA0  /* Slave PIC */
    outb %al, $0x20  /* Master PIC */
    popa
    iret
