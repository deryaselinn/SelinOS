#ifndef MULTIBOOT_H
#define MULTIBOOT_H

#include <stdint.h>

/* Bootloader (GRUB) tarafindan Cekirdege (Kernel'e) gonderilen Makine ve Ekran Karti bilgileri. */
struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t num;
    uint32_t size;
    uint32_t addr;
    uint32_t shndx;
    uint32_t mmap_length;
    uint32_t mmap_addr;
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;

    /* VBE / BIOS Ekran Karti verileri */
    uint32_t vbe_control_info;
    uint32_t vbe_mode_info;
    uint16_t vbe_mode;
    uint16_t vbe_interface_seg;
    uint16_t vbe_interface_off;
    uint16_t vbe_interface_len;

    /* SelinOS GUI Fazimiz icin en kritik bilgiler: Framebuffer Adresleri (Genelde VRAM / Ekran Karti Hafizasi) */
    uint64_t framebuffer_addr;   /* Pixel boyanacak alanin ilk noktasi */
    uint32_t framebuffer_pitch;  /* Ekrandaki bir satirin Byte cinsi boyutlari */
    uint32_t framebuffer_width;  /* Cozunurluk: Genislik (X Pikselleri) */
    uint32_t framebuffer_height; /* Cozunurluk: Yukseklik (Y Pikselleri) */
    uint8_t  framebuffer_bpp;    /* Her piksele atilicak Byte (Biz 32 Bit / RGB Renk kullanacagiz) */
    uint8_t  framebuffer_type;   /* Ekran tip (Linear Graphics Mode) */
    uint8_t  color_info[6];
} __attribute__((packed));

#endif
