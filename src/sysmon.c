#include "sysmon.h"
#include "string.h"
#include "cmos.h"
#include "timer.h"

extern void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
extern void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
extern void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c1, uint32_t c2);
extern void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style);
extern void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);
extern void gui_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color);

#define FONT_STYLE_REGULAR  0
#define FONT_STYLE_TERMINAL 1
#define FONT_STYLE_BOLD     2
#define FONT_STYLE_ITALIC   3

extern int pool_index;
extern int wm_get_window_count(void);

/* ============================================================
 *  SelinOS SİSTEM MONİTÖRÜ v4.0
 *  Vista Task Manager Edition: Aydınlık Aero cam paneller.
 * ============================================================ */

static void draw_aero_card(uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                           const char* title, const char* value, uint32_t title_color) {
    /* Beyaz kart gövdesi + hafif gölge */
    gui_draw_rounded_rect(x + 2, y + 2, w, h, 5, 0xBBCCDD);  /* gölge */
    gui_draw_rounded_rect(x, y, w, h, 5, 0xDDEEF8);           /* dış çerçeve */
    gui_draw_gradient(x + 1, y + 1, w - 2, h / 2, 0xFFFFFF, 0xEEF4FA); /* üst cam */
    gui_draw_gradient(x + 1, y + h / 2, w - 2, h / 2 - 1, 0xE8F0F8, 0xDDE8F0); /* alt */
    gui_draw_line_h(x + 4, y + 26, w - 8, 0xCCDDEE);          /* ayırıcı */
    gui_draw_string_styled(title, x + 10, y + 5, title_color, FONT_STYLE_BOLD);
    gui_draw_string_styled(value, x + 12, y + 32, 0x112233, FONT_STYLE_ITALIC);
}

static void draw_vista_progress(uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                                int value, int max) {
    /* Dış çerçeve (gümüş) */
    gui_draw_rounded_rect(x, y, w, h, 4, 0xAABBCC);
    gui_draw_rect(x + 1, y + 1, w - 2, h - 2, 0xFFFFFF);
    
    /* Dolu kısım (Lime Yeşil — Vista Task Manager) */
    int fill_w = (value * (int)(w - 4)) / (max > 0 ? max : 1);
    if (fill_w > 0) {
        gui_draw_gradient(x + 2, y + 2, fill_w, h / 2 - 2, 0x55DD44, 0x33CC22);
        gui_draw_gradient(x + 2, y + h / 2, fill_w, h / 2 - 2, 0x22AA11, 0x44CC33);
    }
}

void sysmon_render(struct Window* w) {
    uint32_t cx = w->x + 8;
    uint32_t cy = w->y + 42;
    uint32_t cw = w->w - 16;
    int card_h = 58;
    int gap = 8;
    
    /* Pencere arkaplanı — Aydınlık Aero */
    gui_draw_gradient(w->x + 2, w->y + 36, w->w - 4, w->h - 38, 0xEEF4FA, 0xDDE8F2);
    
    /* Başlık çubuğu (Ribbon stili) */
    gui_draw_gradient(cx, cy, cw, 32, 0xDDEEFF, 0xBBDDFF);
    gui_draw_line_h(cx, cy + 32, cw, 0x99BBDD);
    gui_draw_string_styled("Sistem Monitoru", cx + 10, cy + 8, 0x003366, FONT_STYLE_BOLD);
    
    cy += 38;
    
    /* Sistem Bilgisi Kartları (2 sütun) */
    int half_w = (cw - gap) / 2;
    
    draw_aero_card(cx, cy, half_w, card_h, "Isletim Sistemi", "SelinOS v3.5", 0x005588);
    draw_aero_card(cx + half_w + gap, cy, half_w, card_h, "Cekirdek", "SelinOS Kernel C", 0x006699);
    cy += card_h + gap;
    
    draw_aero_card(cx, cy, half_w, card_h, "Mimari", "i386 (x86-32)", 0x227766);
    draw_aero_card(cx + half_w + gap, cy, half_w, card_h, "Bootloader", "Aurora Boot (v2.0)", 0x0055AA);
    cy += card_h + gap;
    
    /* Uptime */
    uint32_t uptime = timer_get_seconds();
    char uptime_str[32];
    char num[12];
    uptime_str[0] = '\0';
    
    int hours = uptime / 3600;
    int mins = (uptime % 3600) / 60;
    int secs = uptime % 60;
    
    int_to_str(hours, num); strcat(uptime_str, num); strcat(uptime_str, "s ");
    int_to_str(mins, num);  strcat(uptime_str, num); strcat(uptime_str, "dk ");
    int_to_str(secs, num);  strcat(uptime_str, num); strcat(uptime_str, "sn");
    
    draw_aero_card(cx, cy, cw, card_h, "Calisma Suresi", uptime_str, 0x005588);
    cy += card_h + gap;
    
    /* Açık Pencere + Saat (Yan yana) */
    char win_str[8];
    int_to_str(wm_get_window_count(), win_str);
    draw_aero_card(cx, cy, half_w, card_h, "Acik Pencere", win_str, 0x006699);
    
    struct rtc_time now;
    cmos_read_rtc(&now);
    char clock_str[16];
    clock_str[0] = '\0';
    int_to_str(now.hour, num); 
    if (now.hour < 10) strcat(clock_str, "0");
    strcat(clock_str, num); strcat(clock_str, ":");
    int_to_str(now.minute, num);
    if (now.minute < 10) strcat(clock_str, "0");
    strcat(clock_str, num); strcat(clock_str, ":");
    int_to_str(now.second, num);
    if (now.second < 10) strcat(clock_str, "0");
    strcat(clock_str, num);
    
    draw_aero_card(cx + half_w + gap, cy, half_w, card_h, "Sistem Saati", clock_str, 0x227766);
    cy += card_h + gap;
    
    /* VFS Bellek Kullanımı — Vista Progress Bar */
    gui_draw_string_styled("VFS Bellek Kullanimi", cx + 4, cy, 0x445566, FONT_STYLE_BOLD);
    cy += 30;
    draw_vista_progress(cx, cy, cw, 22, pool_index, 100);
    cy += 6;
    
    char mem_str[32];
    mem_str[0] = '\0';
    int_to_str(pool_index, num); strcat(mem_str, num);
    strcat(mem_str, " / 100 Node");
    gui_draw_string_styled(mem_str, cx + 10, cy, 0x334455, FONT_STYLE_ITALIC);
}
