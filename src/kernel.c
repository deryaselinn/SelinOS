#include <stdint.h>
#include "multiboot.h"
#include "gui.h"
#include "game.h"
#include "wm.h"
#include "timer.h"
#include "speaker.h"

/* ============================================================
 *  SelinOS v3.5 PRO — ANA ÇEKİRDEK
 *  Boot splash → Masaüstü → Çoklu pencere yöneticisi
 * ============================================================ */

extern void gdt_install();
extern void idt_install();
extern void mouse_install();
extern void shell_init();

void kernel_main(uint32_t magic, struct multiboot_info* mbd) {
    
    /* 1. ADIM: Donanım Temelleri */
    gdt_install();
    idt_install();
    timer_install();   /* PIT 100Hz Timer (YENİ!) */
    mouse_install();
    
    /* İşlemciye kesintileri dinle */
    __asm__ __volatile__("sti");
    
    /* 2. ADIM: GUI Motoru Başlat */
    if (magic == 0x2BADB002) {
        gui_init(mbd);
    }
    
    /* 3. ADIM: Boot Splash Ekranı */
    /* Splash ekranını göster ve ~2 saniye bekle */
    uint32_t splash_start = timer_get_ticks();
    while (timer_get_ticks() - splash_start < 200) {  /* 200 ticks = 2 saniye */
        gui_render_splash();
    }
    
    /* Boot sesi çal */
    speaker_play_boot();
    
    /* 4. ADIM: Pencere Yöneticisini Başlat */
    wm_init(gui_screen_width(), gui_screen_height());
    
    
    /* İlk masaüstü render */
    gui_render_desktop();
    
    /* Terminal koordinatlarını sıfırla */
    terminal_initialize();
    
    /* 5. ADIM: VFS + Shell */
    shell_init();
    
    /* İlk Terminal penceresini otomatik aç */
    wm_open(0, "Terminal");  /* APP_TERMINAL = 0 */
    
    /* ============================================================
     *  ANA RENDER DÖNGÜSÜ (SelinOS v3.5)
     *  Timer tabanlı oyun ilerlemesi + sürekli masaüstü render
     * ============================================================ */
    uint32_t last_game_tick = 0;
    
    while (1) {
        gui_render_desktop();
        
        /* Oyun otomatik hareket (timer tabanlı — sabit hız!) */
        if (game_is_active()) {
            uint32_t now = timer_get_ticks();
            if (now - last_game_tick >= 15) {  /* ~150ms = sabit hız */
                game_tick();
                last_game_tick = now;
            }
        }
    }
}
