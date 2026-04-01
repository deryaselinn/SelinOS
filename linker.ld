/* 
 * SelinOS - Linker Script
 * Belleğin fiziksel haritasında kernelin tam olarak nereye konumlandırılacağını belirler. 
 * Raporun 'Sistem Mimarisi / Bellek Yönetimi' kısmının temel bellek haritası (Memory Map) adreslemelerini temsil eder.
 */

/* Entry point olarak fonksiyonumuzun adını belirt: boot.s'den gelen _start() */
ENTRY(_start)

/* 
 * Kesitler (Sections) düzeni. Yükleme adresi (Load Address).
 * OS dünyasında kernelin varsayılan başlangıç noktası standart olarak 1 Megabyte (0x100000) adresine konur.
 * Bunun öncesindeki (0 - 1MB arası) RAM diliminde genellikle VGA hafıza arabelleği, BIOS, donanım register haritaları vs. ayrılmıştır.
 */
SECTIONS
{
    /* Çekirdeğin belleğe yüklenmeye (loading) başlanacağı base fiziksel adres: 1 MB. */
    . = 1M;

    /* 
     * İlk bölüm .text: Makine kodlarının (Çalıştırılabilir Instruction'lar) yer aldığı kısımdır.
     * Multiboot başlığı (MAGIC numbers vs.) ALIGN edip en başa (0x100000) koymak çok kritiktir. 
     * Aksi takdirde Bootloader çekirdeği doğrulayamaz.
     */
    .text BLOCK(4K) : ALIGN(4K)
    {
        /* Multiboot .section kısmını _ilk sıraya_ zorla yerleştirir */
        *(.multiboot)
        /* Geri kalan normal kod (.text) */
        *(.text)
    }

    /* .rodata (Read-Only Data): Değiştirilemeyen (Constant) veriler. */
    .rodata BLOCK(4K) : ALIGN(4K)
    {
        *(.rodata)
    }

    /* .data: Başlangıç değeri atanmış sıradan Global/Static değişkenler. */
    .data BLOCK(4K) : ALIGN(4K)
    {
        *(.data)
    }

    /* .bss: Başlangıç değeri 0 olan (Uninitialized) değişkenler ve .boot.s içinde ayırdığımız Stack alanı. */
    .bss BLOCK(4K) : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }
}
