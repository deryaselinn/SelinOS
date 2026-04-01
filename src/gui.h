#ifndef GUI_H
#define GUI_H

#include <stdint.h>
#include "multiboot.h"

/* ============================================================
 *  SelinOS v3.0 — PROFESYONEL GUI MOTORU
 *  Responsive tasarım, çoklu pencere, modern UI
 * ============================================================ */

/* Ekran kartı üzerinden piksellerle konuşan GUI Motoru */
void gui_init(struct multiboot_info* mbd);

/* Temel Çizim Fonksiyonları (Backbuffer destekli) */
void gui_draw_pixel(uint32_t x, uint32_t y, uint32_t color);
void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void gui_draw_char(char c, uint32_t x, uint32_t y, uint32_t fg);
void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);

/* Dinamik Font Çizim Aracı */
#define FONT_STYLE_REGULAR  0
#define FONT_STYLE_TERMINAL 1
#define FONT_STYLE_BOLD     2
#define FONT_STYLE_ITALIC   3
void gui_draw_char_styled(char c, uint32_t x, uint32_t y, uint32_t fg, int style);
void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style);

/* Premium Çizim Fonksiyonları */
void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color1, uint32_t color2);
void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t radius, uint32_t color);
void gui_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color);
void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);
uint32_t gui_blend(uint32_t c1, uint32_t c2, uint8_t alpha);

/* Fare (Mouse) Yönetimi */
void gui_handle_mouse(int dx, int dy, int buttons);

/* Masaüstü Render Motoru */
void gui_render_desktop(void);
void gui_render_splash(void);
void gui_refresh(void);

/* Terminal Shell Entegrasyonu */
void terminal_initialize(void);
void terminal_putchar(char c);
void terminal_writestring(const char* data);

/* Terminal pencere render (WM çağırır) */
struct Window;  /* Forward declaration */
void terminal_render(struct Window* w);

/* Ekran boyutu sorgulama */
uint32_t gui_screen_width(void);
uint32_t gui_screen_height(void);

/* Pencere durumu bakcward compat */
int gui_get_win_visible(void);

#endif
