#include "paint.h"
#include "string.h"

extern void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
extern void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
extern void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style);
extern void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);
extern void gui_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color);

#define FONT_STYLE_ITALIC 3

/* ============================================================
 *  SelinOS BOYAMA UYGULAMASI v3.5
 *  Aurora Edition: Neon renk paleti ve lila/pembe tasarim.
 * ============================================================ */

/* Tuval pikselleri (her piksel bir renk indeksi) */
static uint8_t canvas[CANVAS_H][CANVAS_W];
static int paint_color_idx = 0;
static int paint_brush_size = 1;  /* 0=1px, 1=3px, 2=5px */

/* Renk paleti */
#define NUM_COLORS 8
static const uint32_t paint_colors[NUM_COLORS] = {
    0x000000,  /* Siyah */
    0xFFFFFF,  /* Beyaz */
    0xFF2244,  /* Kırmızı */
    0x00CC55,  /* Yeşil */
    0x0088FF,  /* Mavi */
    0xFFCC00,  /* Sarı */
    0x8844DD,  /* Mor */
    0xFF8800,  /* Turuncu */
};

void paint_init(void) {
    paint_color_idx = 0;
    paint_brush_size = 1;
    /* Tuvali beyaz yap */
    for (int y = 0; y < CANVAS_H; y++)
        for (int x = 0; x < CANVAS_W; x++)
            canvas[y][x] = 1;  /* index 1 = beyaz */
}

void paint_handle_mouse(struct Window* w, int mx, int my, int btn) {
    if (!(btn & 1)) return;  /* Sol tuş basılı değilse çık */
    
    int toolbar_h = 50;
    int pad = 10;
    
    /* Araç çubuğunda mı? */
    int tb_y = w->y + 42;
    if (my >= tb_y && my < tb_y + toolbar_h) {
        /* Renk paletine tıklama */
        for (int i = 0; i < NUM_COLORS; i++) {
            int px = w->x + pad + 5 + i * 34;
            int py = tb_y + 10;
            if (mx >= px && mx < px + 24 && my >= py && my < py + 24) {
                paint_color_idx = i;
                return;
            }
        }
        
        /* Fırça boyutu butonları */
        int bbase = w->x + pad + NUM_COLORS * 34 + 30;
        for (int i = 0; i < 3; i++) {
            int bx = bbase + i * 42;
            if (mx >= bx && mx < bx + 36 && my >= tb_y + 10 && my < tb_y + 38) {
                paint_brush_size = i;
                return;
            }
        }
        
        /* Temizle butonu */
        int clear_x = bbase + 3 * 42 + 20;
        if (mx >= clear_x && mx < clear_x + 80 && my >= tb_y + 10 && my < tb_y + 38) {
            for (int y = 0; y < CANVAS_H; y++)
                for (int x = 0; x < CANVAS_W; x++)
                    canvas[y][x] = 1;
            return;
        }
        return;
    }
    
    /* Tuval üzerine çizim */
    int canvas_x = w->x + pad;
    int canvas_y = tb_y + toolbar_h + 4;
    int pixel_size = 3;
    
    int cx = (mx - canvas_x) / pixel_size;
    int cy = (my - canvas_y) / pixel_size;
    
    int radius = paint_brush_size;
    
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            int px = cx + dx;
            int py = cy + dy;
            if (px >= 0 && px < CANVAS_W && py >= 0 && py < CANVAS_H) {
                canvas[py][px] = paint_color_idx;
            }
        }
    }
}

void paint_render(struct Window* w) {
    int pad = 10;
    int toolbar_h = 50; /* Daha geniş Ribbon alanı */
    int tb_y = w->y + 42;
    
    /* MS Paint Ribbon Arkaplanı: Açık Gri/Beyaz Cam Geçişi */
    gui_draw_gradient(w->x + 2, tb_y, w->w - 4, toolbar_h, 0xF5F8FA, 0xE0EAF0);
    gui_draw_line_h(w->x + 2, tb_y + toolbar_h, w->w - 4, 0xAABBCC);
    
    /* Renk paleti çerçevesi */
    gui_draw_rounded_rect(w->x + pad, tb_y + 4, NUM_COLORS * 34 + 10, 40, 4, 0xCCDDEE);
    
    for (int i = 0; i < NUM_COLORS; i++) {
        int px = w->x + pad + 5 + i * 34;
        int py = tb_y + 10;
        
        /* Seçili renk vurgusu (Açık Mavi Seçim) */
        if (i == paint_color_idx) {
            gui_draw_rounded_rect(px - 3, py - 3, 30, 30, 2, 0x88CCFF);
            gui_draw_rect(px - 1, py - 1, 26, 26, 0x000000);
        }
        gui_draw_rect(px, py, 24, 24, paint_colors[i]);
    }
    
    /* Fırça boyutu butonları */
    int bbase = w->x + pad + NUM_COLORS * 34 + 30;
    gui_draw_string_styled("Firca:", bbase - 65, tb_y + 15, 0x224466, FONT_STYLE_ITALIC);
    
    for (int i = 0; i < 3; i++) {
        int bx = bbase + i * 42;
        uint32_t bg = (i == paint_brush_size) ? 0xAADDFF : 0xDFEBF5;
        uint32_t brd = (i == paint_brush_size) ? 0x0088CC : 0xAABBCC;
        
        gui_draw_rounded_rect(bx, tb_y + 10, 36, 28, 4, brd);
        gui_draw_rect(bx + 1, tb_y + 11, 34, 26, bg);
        
        /* Fırça boyutu göstergesi (Siyah) */
        int dot_r = i + 1;
        gui_draw_circle(bx + 18, tb_y + 24, dot_r * 2, 0x111111);
    }
    
    /* Temizle butonu */
    int clear_x = bbase + 3 * 42 + 20;
    gui_draw_rounded_rect(clear_x, tb_y + 10, 80, 28, 4, 0xCCAA99);
    gui_draw_gradient(clear_x + 1, tb_y + 11, 78, 14, 0xFFEEEE, 0xCCAAAA); /* Ribbon buton gradient */
    gui_draw_string_styled("Temizle", clear_x + 6, tb_y + 16, 0x551111, FONT_STYLE_ITALIC);
    
    /* Tuval */
    int canvas_x = w->x + pad;
    int canvas_y = tb_y + toolbar_h + 4;
    int pixel_size = 3;
    
    /* Tuval çerçevesi */
    gui_draw_rect(canvas_x - 1, canvas_y - 1, CANVAS_W * pixel_size + 2, CANVAS_H * pixel_size + 2, 0x2A2A44);
    
    /* Pikselleri çiz (Optimize: Sadece beyaz olmayanları çiz ve grid'i tek seferde hallet) */
    gui_draw_rect(canvas_x, canvas_y, CANVAS_W * pixel_size, CANVAS_H * pixel_size, 0xFFFFFF);
    
    for (int y = 0; y < CANVAS_H; y++) {
        for (int x = 0; x < CANVAS_W; x++) {
            if (canvas[y][x] != 1) {
                gui_draw_rect(canvas_x + x * pixel_size, canvas_y + y * pixel_size,
                             pixel_size, pixel_size, paint_colors[canvas[y][x]]);
            }
        }
    }
}
