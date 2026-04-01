/* 
 * SelinOS - Bootloader Entry Point (assembly)
 * Ödev Raporu (Başlık 4: Önyükleme Süreci): Bu kod Multiboot standartlarına uygundur.
 * GRUB veya QEMU tarafından ilk olarak bu dosya çalıştırılır.
 */

/* Multiboot başlık sabitleri */
.set ALIGN,      1<<0             /* Modülleri sayfa sınırlarına hizala */
.set MEMINFO,    1<<1             /* Bellek haritası (Memory Map) iste */
.set VIDEOMODE,  1<<2             /* Ekran Kartindan GUI (Linear Graphics) Framebuffer Iste */
.set FLAGS,      ALIGN | MEMINFO | VIDEOMODE 
.set MAGIC,      0x1BADB002       
.set CHECKSUM,   -(MAGIC + FLAGS) 

/* 
 * Multiboot başlığı (Header)
 */
.section .multiboot
.align 4
.long MAGIC
.long FLAGS
.long CHECKSUM
/* AOUT Kludge adresleri (Kullanmiyoruz, bos gecilsin) */
.long 0
.long 0
.long 0
.long 0
.long 0
/* VBE / GUI Framebuffer Isteği (1920x1080 Full HD / 32-Bit TrueColor) */
.long 0          /* Mode Type (0 = Linear Graphics Mode Pikseller) */
.long 1920       /* Genislik (Xekselleri) */
.long 1080       /* Yukseklik (Yekselleri) */
.long 32         /* Renk Derinligi (Bits Per Pixel) */

/* 
 * BSS (Block Started by Symbol) alanı: Değişkenler için yığın (Stack) alanı ayır.
 * Stack (Yığın) aşağı doğru büyür, bu yüzden 16384 byte'lık (16 KiB) yer ayırıp
 * en üstünü stack point (esp) olarak kullanacağız. Bu, C kodunun düzgün çalışması için şart.
 */
.section .bss
.align 16
stack_bottom:
.skip 65536 /* 64 KiB */
stack_top:

/* 
 * Çekirdeğin gerçek başlangıç noktası: _start fonksiyonu (Linker bu ismi arar).
 * Burada işlemci şuan 32-bit Korumalı Moddadır (Protected Mode).
 */
.section .text
.global _start
.type _start, @function
_start:
    /* Stack bellek alanını işlemciye bildir (ESP yazmacı - Extended Stack Pointer) */
    mov $stack_top, %esp

    /* 
     * EAX'ta Boot Magic Number (0x2BADB002) ve EBX'te GRUB'un bize verdigi Multiboot structure vardir. 
     * Kernel.c (GUI Motoru) ekran cizmek icin EBX icindeki Multiboot'u parse etmeli. 
     */
    push %ebx  /* Struct adresini gonder */
    push %eax  /* Magic Number gonder */

    /* 
     * İşlemci şu an tam olarak C kodunu çalıştırabilecek durumda. 
     * Kendi yazdığımız kernel_main C fonksiyonuna (argumanli haliyle) zıpla.
     */
    call kernel_main

    /* 
     * Eğer kernel_main fonksiyonundan çıkış yapılırsa (normalde sonsuz döngüde dönmelidir), 
     * güvenli bir şekilde sistemi durdur. 
     * cli: Interruptları kapat (Clear Interrupts).
     * hlt: İşlemciyi uykuya al (Halt).
     * jmp: Bunu sürekli tekrarla (Sonsuz Döngü).
     */
    cli
1:  hlt
    jmp 1b

/* Dosyanın boyutu C derleyicisi (GCC) vs. için hesaplanır */
.size _start, . - _start
