#include "gui.h"
#include "font_pro.h"
#include "string.h"
#include "vfs.h"
#include "cmos.h"
#include "game.h"
#include "wm.h"
#include "timer.h"
#include "calc.h"
#include "filemgr.h"
#include "paint.h"
#include "notepad.h"

/* ============================================================
 *  SelinOS v3.0 - PROFESYONEL MASAÜSTÜ GUI MOTORU
 *  Selin Aurora Theme: Canlı pembe/mor/magenta renk paleti,
 *  splash screen, sağ tık menü, gelişmiş taskbar, modern ikonlar.
 * ============================================================ */

/* Ekran (Framebuffer) Bilgileri */
static uint32_t* framebuffer = 0;
static uint32_t scr_w = 0;
static uint32_t scr_h = 0;
static uint32_t pitch = 0;

/* --- DOUBLE BUFFERING (Arka Tampon) --- */
#define MAX_RES_X 1920
#define MAX_RES_Y 1080
static uint32_t backbuffer[MAX_RES_X * MAX_RES_Y];

/* Forward Declarations */
static void gui_apply_theme_colors(void);

/* --- WALLPAPER CACHE (Bir kez hesapla, sonra kopyala) --- */
static uint32_t wallpaper_cache[MAX_RES_X * MAX_RES_Y];
static int wallpaper_cached = 0;
static int wallpaper_theme = 0; /* 0:Aurora, 1:Sunset, 2:Emerald, 3:Ocean, 4:Obsidian */
static uint32_t theme_accent_color = 0xFF6EC7; /* Dinamik UI vurgu rengi */

/* Terminal Hafızası (Scroll ve Renk Destekli) */
#define TERM_COLS 50
#define TERM_ROWS 14
static char term_buffer[TERM_ROWS][TERM_COLS];
static uint32_t term_colors[TERM_ROWS][TERM_COLS]; /* Her karakter için renk */
static uint32_t term_current_fg = 0xE8E8F0;      /* Varsayılan yazı rengi */
static int term_c = 0, term_r = 0;

/* Fare ve Hover Durumları */
static int mouse_x = 960, mouse_y = 540;
static int mouse_btn = 0, prev_mouse_btn = 0;
static int icon_hover_idx = -1;
static int menu_hover_idx = -1;

/* Başlat Menüsü */
static int start_menu_open = 0;

/* Sağ tık menüsü */
static int context_menu_open = 0;
static int context_menu_x = 0, context_menu_y = 0;

/* Masaüstü ikon tanımları */
#define DESKTOP_ICON_COUNT 7
struct DesktopIcon {
    const char* name;
    int app_type;
    uint32_t color1;
    uint32_t color2;
};

static struct DesktopIcon desktop_icons[DESKTOP_ICON_COUNT] = {
    {"Terminal",   APP_TERMINAL,   0x224466, 0x112233}, /* Slate mavi */
    {"Notepad",    APP_NOTEPAD,    0x33AADD, 0x116688}, /* Camgöbeği */
    {"Hesap Mak.", APP_CALCULATOR, 0x5588AA, 0x335577}, /* Kül mavi */
    {"Dosyalar",   APP_FILEMGR,    0xFFCC33, 0xD4A017}, /* Dosya sarısı klasik */
    {"Monitor",    APP_SYSMON,     0x00D4FF, 0x0088CC}, /* Mavi/Cyan */
    {"Boyama",     APP_PAINT,      0xFF4488, 0xCC3366}, /* Renk için pembe */
    {"Snake",      APP_SNAKE,      0x00FF99, 0x00CC77}, /* Vista yeşili */
};

/* ============================================================
 *  RENK PALETİ (SelinOS Vista Aero Theme)
 * ============================================================ */
#define C_BG_DEEP     0x051015
#define C_BG_MID      0x0A1A25
#define C_TASKBAR_BG  0x0A1A25
#define C_WINDOW_BG   0x102030
#define C_TITLEBAR    0x153040
#define C_BORDER      0x5080A0
#define C_TEXT        0xFFFFFF
#define C_TEXT_DIM    0x88AABB
#define C_GREEN       0x00D4FF
#define C_RED         0xFF4444
#define C_YELLOW      0xFFDD00
#define C_PURPLE      0x22CCFF
#define C_CYAN        0x22EEDD

/* ============================================================
 *  TEMEL ÇİZİM FONKSİYONLARI
 * ============================================================ */

void gui_init(struct multiboot_info* mbd) {
    if (mbd->flags & (1 << 12)) {
        framebuffer = (uint32_t*)(uintptr_t)mbd->framebuffer_addr;
        scr_w = mbd->framebuffer_width;
        scr_h = mbd->framebuffer_height;
        pitch = mbd->framebuffer_pitch;
    }
    gui_apply_theme_colors();
    wallpaper_cached = 0;
}

uint32_t gui_screen_width(void)  { return scr_w; }
uint32_t gui_screen_height(void) { return scr_h; }

void gui_refresh(void) {
    if (!framebuffer) return;
    /* PERFORMANS: memcpy ile toplu kopyalama (piksel piksel yerine) */
    memcpy(framebuffer, backbuffer, scr_w * scr_h * sizeof(uint32_t));
}

void gui_draw_pixel(uint32_t x, uint32_t y, uint32_t color) {
    if (x >= scr_w || y >= scr_h) return;
    backbuffer[y * scr_w + x] = color;
}

void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color) {
    if (x >= scr_w || y >= scr_h) return;
    if (x + w > scr_w) w = scr_w - x;
    if (y + h > scr_h) h = scr_h - y;
    
    for (uint32_t j = 0; j < h; j++) {
        uint32_t* dest = &backbuffer[(y + j) * scr_w + x];
        uint32_t i = 0;
        /* Unroll loop for speed */
        while(i < w) {
            dest[i++] = color;
        }
    }
}

void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color) {
    for (uint32_t i = 0; i < w; i++) gui_draw_pixel(x + i, y, color);
}

uint32_t gui_blend(uint32_t c1, uint32_t c2, uint8_t alpha) {
    uint8_t r1 = (c1 >> 16), g1 = (c1 >> 8), b1 = c1;
    uint8_t r2 = (c2 >> 16), g2 = (c2 >> 8), b2 = c2;
    uint8_t r = (r1 * alpha + r2 * (255 - alpha)) / 255;
    uint8_t g = (g1 * alpha + g2 * (255 - alpha)) / 255;
    uint8_t b = (b1 * alpha + b2 * (255 - alpha)) / 255;
    return (r << 16) | (g << 8) | b;
}

/* ============================================================
 *  PREMIUM ÇİZİM PRİMİTİFLERİ
 * ============================================================ */

void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c1, uint32_t c2) {
    if (h == 0) return;
    for (uint32_t j = 0; j < h; j++) {
        uint8_t r = ((c1 >> 16) & 0xFF) * (h - j) / h + ((c2 >> 16) & 0xFF) * j / h;
        uint8_t g = ((c1 >> 8) & 0xFF) * (h - j) / h + ((c2 >> 8) & 0xFF) * j / h;
        uint8_t b = (c1 & 0xFF) * (h - j) / h + (c2 & 0xFF) * j / h;
        uint32_t color = (r << 16) | (g << 8) | b;
        for (uint32_t i = 0; i < w; i++)
            gui_draw_pixel(x + i, y + j, color);
    }
}

void gui_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color) {
    if (radius == 0) return;
    for (int y = -(int)radius; y <= (int)radius; y++) {
        for (int x = -(int)radius; x <= (int)radius; x++) {
            if (x * x + y * y <= (int)(radius * radius)) {
                gui_draw_pixel(cx + x, cy + y, color);
            }
        }
    }
}

void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color) {
    if (r == 0) { gui_draw_rect(x, y, w, h, color); return; }
    if (r > h / 2) r = h / 2;
    if (r > w / 2) r = w / 2;
    gui_draw_rect(x + r, y, w - 2*r, h, color);
    gui_draw_rect(x, y + r, r, h - 2*r, color);
    gui_draw_rect(x + w - r, y + r, r, h - 2*r, color);
    for (int cy = 0; cy <= (int)r; cy++) {
        for (int cx = 0; cx <= (int)r; cx++) {
            if (cx * cx + cy * cy <= (int)(r * r)) {
                gui_draw_pixel(x + r - cx,       y + r - cy,       color);
                gui_draw_pixel(x + w - r - 1 + cx, y + r - cy,       color);
                gui_draw_pixel(x + r - cx,       y + h - r - 1 + cy, color);
                gui_draw_pixel(x + w - r - 1 + cx, y + h - r - 1 + cy, color);
            }
        }
    }
}

/* ============================================================
 *  HD FONT RENDERER (Gölgeli + 2x Ölçekli)
 * ============================================================ */

void gui_draw_char(char c, uint32_t x, uint32_t y, uint32_t fg) {
    gui_draw_char_styled(c, x, y, fg, FONT_STYLE_REGULAR);
}

void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg) {
    gui_draw_string_styled(str, x, y, fg, FONT_STYLE_REGULAR);
}

void gui_draw_char_styled(char c, uint32_t x, uint32_t y, uint32_t fg, int style) {
    if (c < 32 || c > 126) return;
    unsigned char* glyph = font8x16_pro[(uint8_t)c];
    
    for (int cy = 0; cy < 16; cy++) {
        unsigned char row = glyph[cy];
        for (int cx = 0; cx < 8; cx++) {
            if (row & (0x80 >> cx)) {
                if (style == FONT_STYLE_TERMINAL) {
                    /* Terminal: 1x, ince ve net */
                    gui_draw_pixel(x + cx, y + cy, fg);
                }
                else if (style == FONT_STYLE_BOLD) {
                    /* Bold: 2x ölçek ama daha geniş çizim (kalınlık) */
                    uint32_t px = x + cx * 2;
                    uint32_t py = y + cy * 2;
                    gui_draw_pixel(px,     py,     fg);
                    gui_draw_pixel(px + 1, py,     fg);
                    gui_draw_pixel(px + 2, py,     fg); /* Ekstra kalınlık */
                    gui_draw_pixel(px,     py + 1, fg);
                    gui_draw_pixel(px + 1, py + 1, fg);
                    gui_draw_pixel(px + 2, py + 1, fg); /* Ekstra kalınlık */
                    /* Gölge */
                    gui_draw_pixel(px + 3, py + 2, 0x111118);
                    gui_draw_pixel(px + 2, py + 3, 0x111118);
                }
                else if (style == FONT_STYLE_ITALIC) {
                    /* Italic: 2x ölçek, üst kısımlar sağa kayık */
                    int skew = (16 - cy) / 3; 
                    uint32_t px = x + cx * 2 + skew;
                    uint32_t py = y + cy * 2;
                    gui_draw_pixel(px,     py,     fg);
                    gui_draw_pixel(px + 1, py,     fg);
                    gui_draw_pixel(px,     py + 1, fg);
                    gui_draw_pixel(px + 1, py + 1, fg);
                }
                else {
                    /* Regular: Standart 2x + Gölgeli */
                    uint32_t px = x + cx * 2;
                    uint32_t py = y + cy * 2;
                    gui_draw_pixel(px,     py,     fg);
                    gui_draw_pixel(px + 1, py,     fg);
                    gui_draw_pixel(px,     py + 1, fg);
                    gui_draw_pixel(px + 1, py + 1, fg);
                    gui_draw_pixel(px + 2, py + 1, 0x111118);
                    gui_draw_pixel(px + 1, py + 2, 0x111118);
                    gui_draw_pixel(px + 2, py + 2, 0x111118);
                }
            }
        }
    }
}

void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style) {
    int spacing = 16;
    if (style == FONT_STYLE_TERMINAL) spacing = 8;
    else if (style == FONT_STYLE_BOLD) spacing = 18;
    
    while(*str) { 
        gui_draw_char_styled(*str++, x, y, fg, style); 
        x += spacing; 
    }
}

/* ============================================================
 *  AURORA NEBULA ARKAPLAN (Matematiksel, Cache'li)
 * ============================================================ */

static void gui_apply_theme_colors(void) {
    switch (wallpaper_theme) {
        case 1: theme_accent_color = 0xFFBB33; break; /* Sunset */
        case 2: theme_accent_color = 0x00FF99; break; /* Emerald */
        case 3: theme_accent_color = 0x00D4FF; break; /* Ocean */
        case 4: theme_accent_color = 0x997AAA; break; /* Obsidian */
        default: theme_accent_color = 0x22CCFF; break; /* Vista Aero Blue */
    }
}

static void render_wallpaper(void) {
    if (wallpaper_cached) {
        memcpy(backbuffer, wallpaper_cache, scr_w * scr_h * sizeof(uint32_t));
        return;
    }
    
    /* ============================================================
     *  SelinOS Windows Vista Okyanus Yeşili / Koyu Mavi Aurora
     *  Koyu yeşil, camgöbeği, mavi gradient ve aurora dalgaları
     * ============================================================ */
    
    for (uint32_t y = 0; y < scr_h; y++) {
        uint8_t r, g, b;
        
        if (y < scr_h / 2) {
            /* Üst Bölge: Koyu okyanus mavisi -> Camgöbeği/mavi geçiş */
            uint32_t t = (y * 255) / (scr_h / 2);
            r = 0   + (t * 20)  / 255;    /* 0 -> 20 */
            g = 20  + (t * 80)  / 255;    /* 20 -> 100 */
            b = 60  + (t * 120) / 255;    /* 60 -> 180 */
        } else {
            /* Alt Bölge: Camgöbeği -> Koyu zümrüt yeşili geçiş */
            uint32_t t = ((y - scr_h / 2) * 255) / (scr_h / 2);
            r = 20  - (t * 15)  / 255;    /* 20 -> 5  */
            g = 100 + (t * 50)  / 255;    /* 100 -> 150 */
            b = 180 - (t * 100) / 255;    /* 180 -> 80 */
        }
        
        for (uint32_t x = 0; x < scr_w; x++) {
            uint8_t fr = r, fg = g, fb = b;
            
            /* Aurora Işık Bandı (dalgalı camgöbeği/mavi highlight) */
            int wave1 = ((x * 4) + (y * 2)) / 10;
            int wave2 = ((x * 2) - (y * 5)) / 15;
            int band_center = (int)(scr_h / 2) + ((wave1 % 100) - 50);
            int band_dist = (int)y - band_center;
            
            if (band_dist < 0) band_dist = -band_dist;
            
            /* İlk ana dalga */
            if (band_dist < 120) {
                int glow = (120 - band_dist) * 3 / 2;
                if (fr + glow / 4 < 255) fr += glow / 4; else fr = 255;
                if (fg + glow > 255) fg = 255; else fg += glow;
                if (fb + glow > 255) fb = 255; else fb += glow;
            }
            
            /* İkinci çapraz dalga efekti */
            int band2_dist = (int)y - (int)(scr_h * 2 / 3) + ((wave2 % 150) - 75);
            if (band2_dist < 0) band2_dist = -band2_dist;
            if (band2_dist < 80) {
                int glow2 = (80 - band2_dist) * 2;
                if (fg + glow2 > 255) fg = 255; else fg += glow2;
                if (fb + glow2 / 2 < 255) fb += glow2 / 2; else fb = 255;
            }
            
            /* Sol üstten vuran ışık huzmesi */
            int beam_dist = (x + y * 2) / 3;
            if (beam_dist > 200 && beam_dist < 400) {
                int beam_glow = (100 - ((beam_dist - 300) > 0 ? (beam_dist - 300) : -(beam_dist - 300))) / 2;
                if (beam_glow > 0) {
                    if (fr + beam_glow / 3 < 255) fr += beam_glow / 3; else fr = 255;
                    if (fg + beam_glow > 255) fg = 255; else fg += beam_glow;
                    if (fb + beam_glow > 255) fb = 255; else fb += beam_glow;
                }
            }
            
            backbuffer[y * scr_w + x] = ((uint32_t)fr << 16) | ((uint32_t)fg << 8) | (uint32_t)fb;
        }
    }
    
    /* Cache: bir kere hesapla, sonra kopyala */
    memcpy(wallpaper_cache, backbuffer, scr_w * scr_h * sizeof(uint32_t));
    wallpaper_cached = 1;
}

/* ============================================================
 *  MASAÜSTÜ İKONLARI (Tıklanabilir Uygulama İkonları)
 * ============================================================ */

static void render_desktop_icon(int idx, uint32_t x, uint32_t y) {
    struct DesktopIcon* icon = &desktop_icons[idx];
    int icon_size = 60;
    int is_hover = (icon_hover_idx == idx);
    
    /* Gölge (Vista drop shadow) */
    gui_draw_rounded_rect(x + 3, y + 3, icon_size, icon_size, 10, 0x112233);
    
    /* Hover efekti: Dış parlak çerçeve */
    if (is_hover) {
        gui_draw_rounded_rect(x - 3, y - 3, icon_size + 6, icon_size + 6, 12, 0x88CCFF);
        gui_draw_rounded_rect(x - 1, y - 1, icon_size + 2, icon_size + 2, 11, 0xCCEEFF);
    }
    
    /* İkon arkaplan: Aero Cam Gradient — her uygulamaya özel */
    uint32_t c1 = icon->color1;
    uint32_t c2 = icon->color2;
    gui_draw_rounded_rect(x, y, icon_size, icon_size, 10, c2);
    gui_draw_gradient(x + 2, y + 2, icon_size - 4, icon_size / 2 - 2, c1, c2);
    gui_draw_gradient(x + 2, y + icon_size / 2, icon_size - 4, icon_size / 2 - 2, c2, c1);
    
    /* Cam üst yansıma (Glass highlight) */
    for (int cy = 0; cy < icon_size / 3; cy++) {
        uint32_t alpha_color = gui_blend(0xFFFFFF, c1, 100 + cy * 6);
        gui_draw_rect(x + 6, y + 3 + cy, icon_size - 12, 1, alpha_color);
    }
    
    /* Uygulama simgeleri — her biri tamamen farklı ve Vista tarzı */
    switch (icon->app_type) {
        case APP_TERMINAL:
            /* Terminal: Siyah ekran, yeşil imleç, beyaz metin */
            gui_draw_rounded_rect(x + 10, y + 10, 40, 30, 4, 0x000000);
            gui_draw_rect(x + 12, y + 12, 36, 26, 0x050A0F);
            gui_draw_gradient(x + 12, y + 12, 36, 6, 0x102020, 0x050A0F);
            gui_draw_string(">", x + 14, y + 16, 0x00FF88);
            gui_draw_string("_", x + 24, y + 16, 0x00FF88);
            gui_draw_rect(x + 14, y + 30, 14, 1, 0x006644);
            gui_draw_rect(x + 14, y + 33, 22, 1, 0x006644);
            break;
        case APP_NOTEPAD:
            /* Notepad: Beyaz kağıt, mavi çerçeve, mavi kalem */
            gui_draw_rect(x + 14, y + 8, 30, 38, 0x88AACC); /* çerçeve */
            gui_draw_rect(x + 15, y + 9, 28, 36, 0xFFFFFF); /* kağıt */
            gui_draw_rect(x + 37, y + 8, 7, 7, 0xCCDDEE);   /* köşe bük */
            gui_draw_rect(x + 19, y + 15, 18, 2, 0x88BBDD);
            gui_draw_rect(x + 19, y + 21, 22, 2, 0xAABBCC);
            gui_draw_rect(x + 19, y + 27, 16, 2, 0xAABBCC);
            gui_draw_rect(x + 19, y + 33, 20, 2, 0xCCDDEE);
            /* Mavi kalem */
            gui_draw_rect(x + 42, y + 28, 3, 16, 0x0066CC);
            gui_draw_rect(x + 42, y + 44, 3, 2, 0xFFCC00);
            break;
        case APP_CALCULATOR:
            /* Hesap Makinesi: Cam ekranlı, gri butonlu */
            gui_draw_rounded_rect(x + 10, y + 8, 40, 40, 5, 0xBBCCDD);
            gui_draw_gradient(x + 11, y + 9, 38, 12, 0xFFFFFF, 0xDDE8F0);
            gui_draw_rect(x + 13, y + 11, 34, 8, 0xEEF4FA);
            gui_draw_string("42", x + 25, y + 9, 0x112233);
            /* Buton gridleri */
            for(int r = 0; r < 3; r++) {
                for(int c = 0; c < 3; c++) {
                    uint32_t bc = (c == 2) ? 0xDD8844 : 0xDDE8F0;
                    gui_draw_rect(x + 13 + c * 12, y + 24 + r * 8, 10, 6, bc);
                }
            }
            break;
        case APP_FILEMGR:
            /* Dosyalar: Klasik Vista sarı klasör */
            gui_draw_rounded_rect(x + 8, y + 18, 44, 28, 5, 0xCC9911);
            gui_draw_rounded_rect(x + 9, y + 19, 42, 26, 4, 0xFFDD55);
            gui_draw_gradient(x + 10, y + 20, 40, 12, 0xFFEE88, 0xFFDD55);
            gui_draw_rect(x + 10, y + 12, 18, 10, 0xCC9911);
            gui_draw_rect(x + 11, y + 13, 16, 8, 0xFFCC33);
            /* Klasör içi dosya çizgileri */
            gui_draw_rect(x + 14, y + 29, 20, 2, 0xEEBB22);
            gui_draw_rect(x + 14, y + 34, 28, 2, 0xEEBB22);
            break;
        case APP_SYSMON:
            /* Sistem Monitörü: Beyaz/mavi grafik penceresi */
            gui_draw_rounded_rect(x + 8, y + 8, 44, 38, 5, 0x88AACC);
            gui_draw_rect(x + 10, y + 10, 40, 34, 0xF8FBFD);
            /* Yeşil progress bar */
            gui_draw_rect(x + 14, y + 14, 32, 6, 0xEEF0F2);
            gui_draw_rect(x + 14, y + 14, 22, 6, 0x55DD44);
            /* Mavi EKG çizgisi */
            gui_draw_line_h(x + 14, y + 30, 6, 0x0088FF);
            gui_draw_pixel(x + 20, y + 28, 0x0088FF);
            gui_draw_pixel(x + 21, y + 24, 0x0088FF);
            gui_draw_pixel(x + 22, y + 20, 0x0088FF);
            gui_draw_pixel(x + 23, y + 26, 0x0088FF);
            gui_draw_pixel(x + 24, y + 34, 0x0088FF);
            gui_draw_pixel(x + 25, y + 30, 0x0088FF);
            gui_draw_line_h(x + 26, y + 30, 18, 0x0088FF);
            break;
        case APP_PAINT:
            /* Boyama: Beyaz tuval, renkli boya damlası */
            gui_draw_rect(x + 12, y + 10, 36, 32, 0xAABBCC); /* çerçeve */
            gui_draw_rect(x + 13, y + 11, 34, 30, 0xFFFFFF); /* tuval */
            /* Boya renk damlaları */
            gui_draw_circle(x + 22, y + 22, 5, 0xFF2244);
            gui_draw_circle(x + 36, y + 20, 5, 0x0088FF);
            gui_draw_circle(x + 28, y + 34, 5, 0x00CC55);
            gui_draw_circle(x + 40, y + 32, 4, 0xFFCC00);
            /* Fırça (kahve sapı) */
            gui_draw_rect(x + 42, y + 8, 3, 14, 0x8B5A2B);
            gui_draw_rect(x + 41, y + 22, 5, 4, 0xCCCCCC);
            break;
        case APP_SNAKE:
            /* Snake: Mavi elektrik yılan — gövde kıvrımı */
            gui_draw_rect(x + 12, y + 14, 36, 12, 0x0088FF);
            gui_draw_rect(x + 12, y + 26, 12, 14, 0x0088FF);
            gui_draw_rect(x + 24, y + 30, 24, 10, 0x0066DD);
            /* Kafa */
            gui_draw_rect(x + 40, y + 14, 14, 12, 0x44BBFF);
            gui_draw_rect(x + 48, y + 18, 4, 3, 0xFFFFFF); /* Göz */
            gui_draw_rect(x + 50, y + 19, 2, 1, 0x000000); /* Göz bebeği */
            /* Cam yansıma */
            gui_draw_rect(x + 14, y + 14, 26, 3, 0x55CCFF);
            /* Altın skor yıldızı */
            gui_draw_circle(x + 22, y + 38, 4, 0xFFAA00);
            gui_draw_circle(x + 22, y + 37, 2, 0xFFDD55);
            break;
    }
    
    /* İkon ismi — metin gölgesi + parlak beyaz */
    int name_len = strlen(icon->name);
    int name_x = x + (icon_size - name_len * 16) / 2;
    gui_draw_string(icon->name, name_x + 1, y + icon_size + 8, 0x112233); /* Gölge */
    gui_draw_string(icon->name, name_x, y + icon_size + 7, is_hover ? 0x88CCFF : 0xFFFFFF);
}

static void render_desktop_icons(void) {
    int icon_spacing_x = 120;
    int icon_spacing_y = 110;
    int start_x = 40;
    int start_y = 60;
    
    for (int i = 0; i < DESKTOP_ICON_COUNT; i++) {
        int col = i / 4;
        int row = i % 4;
        int x = start_x + col * icon_spacing_x;
        int y = start_y + row * icon_spacing_y;
        render_desktop_icon(i, x, y);
    }
}

/* ============================================================
 *  PROFESYONEL FARE İMLECİ (Arrow Cursor)
 * ============================================================ */

static void render_cursor(int mx, int my) {
    static const uint8_t cursor[16][12] = {
        {1,0,0,0,0,0,0,0,0,0,0,0},
        {1,1,0,0,0,0,0,0,0,0,0,0},
        {1,2,1,0,0,0,0,0,0,0,0,0},
        {1,2,2,1,0,0,0,0,0,0,0,0},
        {1,2,2,2,1,0,0,0,0,0,0,0},
        {1,2,2,2,2,1,0,0,0,0,0,0},
        {1,2,2,2,2,2,1,0,0,0,0,0},
        {1,2,2,2,2,2,2,1,0,0,0,0},
        {1,2,2,2,2,2,2,2,1,0,0,0},
        {1,2,2,2,2,2,2,2,2,1,0,0},
        {1,2,2,2,2,2,1,1,1,1,1,0},
        {1,2,2,1,2,2,1,0,0,0,0,0},
        {1,2,1,0,1,2,2,1,0,0,0,0},
        {1,1,0,0,1,2,2,1,0,0,0,0},
        {1,0,0,0,0,1,2,2,1,0,0,0},
        {0,0,0,0,0,1,1,1,0,0,0,0},
    };
    for (int cy = 0; cy < 16; cy++) {
        for (int cx = 0; cx < 12; cx++) {
            if (cursor[cy][cx] == 1)
                gui_draw_pixel(mx + cx, my + cy, 0x000000);
            else if (cursor[cy][cx] == 2)
                gui_draw_pixel(mx + cx, my + cy, 0xFFFFFF);
        }
    }
}

/* ============================================================
 *  CAM EFEKTLİ GÖREV ÇUBUĞU (Glass Taskbar v3.0)
 * ============================================================ */

static void render_taskbar(void) {
    uint32_t tb_h = scr_h / 18;
    if (tb_h < 44) tb_h = 44;
    if (tb_h > 60) tb_h = 60;
    uint32_t tb_y = scr_h - tb_h;
    
    /* VISTA AERO GLASS GÖREV ÇUBUĞU: Koyu, mavi/gri alt tabanlı saydamımsı cam efekti */
    gui_draw_rect(0, tb_y, scr_w, tb_h, 0x051015);
    gui_draw_gradient(0, tb_y, scr_w, tb_h / 2, 0x203540, 0x0A1A25);  /* Üst parıltı (Glass reflection) */
    
    /* Üst Cam Kenarı (Aero Parlaklık Çizgisi) */
    gui_draw_line_h(0, tb_y, scr_w, 0x5080A0);
    gui_draw_line_h(0, tb_y + 1, scr_w, 0x2A506A);
    
    /* === VISTA BAŞLAT BUTONU (ORB) === */
    int orb_r = (tb_h / 2) + 6; /* Görev çubuğundan hafifçe dışarı taşar */
    int orb_x = 35;
    int orb_y = tb_y + (tb_h / 2) - 2;
    
    /* Orb Dış Kenar (Siyah/Koyu Mavi Kılıf) */
    gui_draw_circle(orb_x, orb_y, orb_r, 0x020810);
    /* Orb İç Gradient (Yeşil/Mavi Cam) */
    gui_draw_circle(orb_x, orb_y, orb_r - 2, 0x00AADD);
    /* Orb İç Parıltı / Glow */
    gui_draw_circle(orb_x, orb_y, orb_r - 4, 0x22CCFF);
    
    /* Orb Parlak Dokunuş (Üst Yarı Işık Yansıması) */
    for (int cy = -(int)orb_r; cy <= 0; cy++) {
        for (int cx = -(int)orb_r; cx <= (int)orb_r; cx++) {
            if (cx * cx + cy * cy <= (orb_r - 4) * (orb_r - 4)) {
                if (cy < -2) {
                    gui_draw_pixel(orb_x + cx, orb_y + cy, 0x88EEFF); /* Highlight */
                }
            }
        }
    }
    
    /* Orb İçi Logo ("S" - Selin) */
    gui_draw_string("S", orb_x - 6, orb_y - 8, 0xFFFFFF);
    /* Logoya hafif gölge alevi efekti (opsiyonel) */
    gui_draw_string("S", orb_x - 5, orb_y - 7, 0x005588);
    
    /* === PENCERE TAB'LARI === */
    int tab_x = orb_x + orb_r + 20;
    int tab_w = 160;
    int tab_h = tb_h - 14;
    int active_id = wm_get_active();
    
    for (int i = 0; i < wm_z_count && tab_x + tab_w < (int)scr_w - 200; i++) {
        int id = wm_z_order[i];
        struct Window* w = wm_get_window(id);
        if (!w || !w->active) continue;
        
        uint32_t tab_bg = (id == active_id) ? 0x1E1E38 : 0x14142A;
        gui_draw_rounded_rect(tab_x, tb_y + 7, tab_w, tab_h, 6, tab_bg);
        
        if (id == active_id) {
            gui_draw_line_h(tab_x + 5, tb_y + 7, tab_w - 10, theme_accent_color);
        }
        
        /* Tab başlığı (kısa) */
        char short_title[12];
        int j = 0;
        while (w->title[j] && j < 9) { short_title[j] = w->title[j]; j++; }
        short_title[j] = '\0';
        
        uint32_t title_fg = (id == active_id) ? theme_accent_color : C_TEXT_DIM;
        gui_draw_string(short_title, tab_x + 12, tb_y + (tb_h - 28) / 2, title_fg);
        
        /* Minimize göstergesi */
        if (w->minimized) {
            gui_draw_string("_", tab_x + tab_w - 20, tb_y + (tb_h - 28) / 2, C_YELLOW);
        }
        
        tab_x += tab_w + 6;
    }
    
    /* === SAAT (CMOS Hardware) === */
    struct rtc_time now;
    cmos_read_rtc(&now);
    
    char clock_str[12];
    clock_str[0] = (now.hour / 10) + '0';
    clock_str[1] = (now.hour % 10) + '0';
    clock_str[2] = ':';
    clock_str[3] = (now.minute / 10) + '0';
    clock_str[4] = (now.minute % 10) + '0';
    clock_str[5] = ':';
    clock_str[6] = (now.second / 10) + '0';
    clock_str[7] = (now.second % 10) + '0';
    clock_str[8] = '\0';
    gui_draw_string(clock_str, scr_w - 150, tb_y + (tb_h - 40) / 2, C_TEXT);
    
    /* Tarih */
    char date_str[12];
    date_str[0] = (now.day / 10) + '0';
    date_str[1] = (now.day % 10) + '0';
    date_str[2] = '/';
    date_str[3] = (now.month / 10) + '0';
    date_str[4] = (now.month % 10) + '0';
    date_str[5] = '\0';
    gui_draw_string(date_str, scr_w - 135, tb_y + (tb_h - 40) / 2 + 22, C_TEXT_DIM);
}

/* ============================================================
 *  BAŞLAT MENÜSÜ (Kategorili, Geniş)
 * ============================================================ */

#define MENU_W 280
#define MENU_H 400

static void render_start_menu(void) {
    if (!start_menu_open) return;
    
    uint32_t tb_h = scr_h / 18;
    if (tb_h < 44) tb_h = 44;
    if (tb_h > 60) tb_h = 60;
    
    uint32_t mx = 10;
    uint32_t my = scr_h - tb_h - MENU_H - 8;
    int item_h = 34;
    
    /* Vista Aero Cam Başlat Menüsü Arkaplanı */
    gui_draw_rounded_rect(mx, my, MENU_W, MENU_H, 12, 0x051520);
    gui_draw_rect(mx + 3, my + 3, MENU_W - 6, MENU_H - 6, 0x0A2030);
    
    /* Başlık Alanı Aero Yansıması */
    gui_draw_gradient(mx + 3, my + 3, MENU_W - 6, 42, 0x1A405A, 0x0A2030);
    gui_draw_string("SelinOS v3.5", mx + 25, my + 12, theme_accent_color);
    gui_draw_line_h(mx + 10, my + 46, MENU_W - 20, C_BORDER);
    
    uint32_t iy = my + 52;
    
    /* --- UYGULAMALAR --- */
    gui_draw_string("Uygulamalar", mx + 14, iy, C_TEXT_DIM);
    iy += 28;
    
    /* Helper for menu item with hover */
    auto void draw_menu_item(int idx, uint32_t icon_clr, const char* name, const char* icon_txt) {
        int is_h = (menu_hover_idx == idx);
        if (is_h) gui_draw_rect(mx + 6, iy, MENU_W - 12, item_h, 0x252545);
        else      gui_draw_rect(mx + 8, iy, MENU_W - 16, item_h, 0x161630);
        
        gui_draw_rounded_rect(mx + 14, iy + 5, 24, 24, 4, icon_clr);
        if (icon_txt) gui_draw_string(icon_txt, mx + 16, iy + 5, 0x000000);
        gui_draw_string(name, mx + 48, iy + 7, is_h ? theme_accent_color : C_TEXT);
        iy += item_h + 4;
    }

    draw_menu_item(0, C_GREEN, "Terminal", ">_");
    draw_menu_item(1, 0x3388FF, "Notepad", 0);
    draw_menu_item(2, 0xFF8800, "Hesap Mak.", 0);
    draw_menu_item(3, 0xF0C830, "Dosyalar", 0);
    draw_menu_item(4, C_PURPLE, "Boyama", 0);
    iy += 4;
    
    /* --- OYUNLAR --- */
    gui_draw_line_h(mx + 10, iy, MENU_W - 20, C_BORDER);
    iy += 6;
    gui_draw_string("Oyunlar", mx + 14, iy, C_TEXT_DIM);
    iy += 28;
    
    draw_menu_item(5, 0x00DD55, "Snake", 0);
    iy += 4;
    
    /* --- SİSTEM --- */
    gui_draw_line_h(mx + 10, iy, MENU_W - 20, C_BORDER);
    iy += 6;
    gui_draw_string("Sistem", mx + 14, iy, C_TEXT_DIM);
    iy += 28;
    
    draw_menu_item(6, C_CYAN, "Monitor", 0);
    draw_menu_item(7, C_RED, "Kapat", 0);
}

/* ============================================================
 *  SAĞ TIK BAĞLAM MENÜSÜ
 * ============================================================ */

#define CTX_W 200
#define CTX_H 210 /* Biraz daha genişlettik */

static void render_context_menu(void) {
    if (!context_menu_open) return;
    
    int x = context_menu_x;
    int y = context_menu_y;
    if (x + CTX_W > (int)scr_w) x = scr_w - CTX_W;
    if (y + CTX_H > (int)scr_h) y = scr_h - CTX_H;
    
    gui_draw_rounded_rect(x, y, CTX_W, CTX_H, 8, 0x0E0E22);
    gui_draw_rect(x + 2, y + 2, CTX_W - 4, CTX_H - 4, 0x131330);
    
    int item_h = 32;
    int iy = y + 8;
    
    auto void draw_ctx_item(int idx, const char* name, uint32_t clr) {
        int is_h = (menu_hover_idx == idx + 100);
        if (is_h) gui_draw_rect(x + 4, iy, CTX_W - 8, item_h, 0x222240);
        else      gui_draw_rect(x + 6, iy, CTX_W - 12, item_h, 0x181838);
        gui_draw_string(name, x + 16, iy + 6, is_h ? theme_accent_color : clr);
        iy += item_h + 4;
    }

    draw_ctx_item(0, "Yeni Klasor", C_TEXT);
    draw_ctx_item(1, "Yeni Dosya", C_TEXT);
    draw_ctx_item(2, "Terminal Ac", C_GREEN);
    draw_ctx_item(4, "Arkaplani Degistir", 0xFFBB33);
    
    gui_draw_line_h(x + 10, iy, CTX_W - 20, C_BORDER);
    iy += 8;
    
    draw_ctx_item(3, "Hakkinda", theme_accent_color);
}

/* ============================================================
 *  BOOT SPLASH SCREEN
 * ============================================================ */

void gui_render_splash(void) {
    if (!framebuffer) return;
    
    /* SelinOS Vista Aurora arkaplan: Teâl / Okyanus Yeşili gradient */
    for (uint32_t y = 0; y < scr_h; y++) {
        uint8_t r = 5  + (y * 10) / scr_h;
        uint8_t g = 20 + (y * 50) / scr_h;
        uint8_t b = 40 + (y * 100)/ scr_h;
        uint32_t color = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
        gui_draw_line_h(0, y, scr_w, color);
    }
    
    /* SelinOS ASCII Logo */
    uint32_t lx = scr_w / 2 - 160;
    uint32_t ly = scr_h / 2 - 100;
    gui_draw_string("  ___      _ _       ___  ___", lx, ly,       theme_accent_color);
    gui_draw_string(" / __| ___| (_)_ _  / _ \\/ __|  ", lx, ly + 25, theme_accent_color);
    gui_draw_string(" \\__ \\/ -_) | | ' \\| (_) \\__ \\", lx, ly + 50, theme_accent_color);
    gui_draw_string(" |___/\\___|_|_|_||_|\\___/|___/", lx, ly + 75, theme_accent_color);
    
    /* Alt yazılar */
    gui_draw_string("v3.5 PRO Aurora Edition", scr_w / 2 - 110, ly + 120, C_TEXT_DIM);
    gui_draw_string("by Selin", scr_w / 2 - 40, ly + 145, C_YELLOW);
    
    /* Yükleniyor barı — pembe/mor gradient */
    uint32_t bar_w = 400;
    uint32_t bar_x = (scr_w - bar_w) / 2;
    uint32_t bar_y = ly + 195;
    gui_draw_rounded_rect(bar_x, bar_y, bar_w, 14, 7, 0x1A0030);
    
    /* Bar animasyonu */
    uint32_t ticks = timer_get_ticks();
    uint32_t fill = (ticks * bar_w) / 200;
    if (fill > bar_w - 4) fill = bar_w - 4;
    if (fill > 0) {
        /* Pembe gradient bar */
        for (uint32_t i = 0; i < fill; i++) {
            uint8_t r2 = 120 + (i * 135) / (bar_w > 0 ? bar_w : 1);
            uint8_t g2 = 20  + (i * 30)  / (bar_w > 0 ? bar_w : 1);
            uint8_t b2 = 200 + (i * 55)  / (bar_w > 0 ? bar_w : 1);
            for (uint32_t bj = 2; bj < 12; bj++)
                gui_draw_pixel(bar_x + 2 + i, bar_y + bj,
                               ((uint32_t)r2 << 16) | ((uint32_t)g2 << 8) | b2);
        }
    }
    
    gui_draw_string("Sistem bilesenleri yukleniyor...", scr_w / 2 - 140, bar_y + 34, 0xAA88CC);
    
    gui_refresh();
}

/* ============================================================
 *  TERMİNAL RENDER (WM penceresinde)
 * ============================================================ */

void terminal_render(struct Window* w) {
    /* Aero Glass Şeffaf/Karanlık Terminal Arkaplanı */
    gui_draw_gradient(w->x + 2, w->y + 36, w->w - 4, w->h - 38, 0x050F15, 0x02050A);
    gui_draw_rect(w->x + 4, w->y + 38, w->w - 8, w->h - 42, 0x010305);
    
    /* Terminal satırlarını pencere içinde çiz (1x FONT_STYLE_TERMINAL kullanılarak) */
    int char_w = 8;
    int char_h = 16;
    int max_cols = (w->w - 20) / char_w;
    int max_rows = (w->h - 50) / char_h;
    if (max_cols > TERM_COLS) max_cols = TERM_COLS;
    if (max_rows > TERM_ROWS) max_rows = TERM_ROWS;
    
    /* Aero Glass Sol Çizgi Vurgusu */
    gui_draw_rect(w->x + 4, w->y + 38, 4, w->h - 42, 0x00FF88);
    
    for (int r = 0; r < max_rows; r++) {
        for (int c = 0; c < max_cols; c++) {
            if (term_buffer[r][c] != 0) {
                uint32_t cx = w->x + 12 + (c * char_w);
                uint32_t cy = w->y + 42 + (r * char_h);
                gui_draw_char_styled(term_buffer[r][c], cx, cy, term_colors[r][c], FONT_STYLE_TERMINAL);
            }
        }
    }
    
    /* Yanıp sönen terminal imleci */
    if ((timer_get_ticks() / 50) % 2 == 0) {
        uint32_t cursor_x = w->x + 12 + (term_c * char_w);
        uint32_t cursor_y = w->y + 42 + (term_r * char_h);
        gui_draw_rect(cursor_x, cursor_y, char_w, char_h, 0x00FF88);
    }
}

/* ============================================================
 *  NİHAİ MASAÜSTÜ RENDER MOTORU
 * ============================================================ */

void gui_render_desktop(void) {
    if (!framebuffer) return;
    
    /* 1. Wallpaper (cache'li) */
    render_wallpaper();
    
    /* 2. Masaüstü İkonları (tıklanabilir) */
    render_desktop_icons();
    
    /* 3. Tüm Pencereler (WM z-sırasına göre) */
    wm_render_all();
    
    /* 4. Görev Çubuğu */
    render_taskbar();
    
    /* 5. Başlat Menüsü */
    render_start_menu();
    
    /* 6. Sağ Tık Menüsü */
    render_context_menu();
    
    /* 7. Fare İmleci (en son) */
    render_cursor(mouse_x, mouse_y);
    
    /* Backbuffer'ı ekrana aktar */
    gui_refresh();
}

/* ============================================================
 *  FARE GİRDİ İŞLEYİCİSİ (v3.0)
 * ============================================================ */

int gui_get_win_visible(void) { return wm_get_active() >= 0; }

void gui_handle_mouse(int dx, int dy, int btn) {
    mouse_x += dx;
    mouse_y += dy;
    if (mouse_x < 0) mouse_x = 0;
    if (mouse_y < 0) mouse_y = 0;
    if (mouse_x > (int)scr_w - 1) mouse_x = scr_w - 1;
    if (mouse_y > (int)scr_h - 1) mouse_y = scr_h - 1;
    
    /* Hover Tespiti */
    icon_hover_idx = -1;
    menu_hover_idx = -1;
    
    /* 1. İkonlar */
    int is_ix = 40, is_iy = 60, is_sz = 56;
    for (int i = 0; i < DESKTOP_ICON_COUNT; i++) {
        int ix = is_ix + (i / 4) * 120;
        int iy = is_iy + (i % 4) * 110;
        if (mouse_x >= ix && mouse_x < ix + is_sz &&
            mouse_y >= iy && mouse_y < iy + is_sz + 40) {
            icon_hover_idx = i;
        }
    }
    
    /* 2. Başlat Menüsü */
    if (start_menu_open) {
        uint32_t mbx = 10, mby = scr_h - (scr_h/18 > 60 ? 60 : (scr_h/18 < 44 ? 44 : scr_h/18)) - MENU_H - 8;
        if (mouse_x >= (int)mbx && mouse_x < (int)(mbx + MENU_W) &&
            mouse_y >= (int)mby && mouse_y < (int)(mby + MENU_H)) {
            int rel_y = mouse_y - mby;
            if (rel_y >= 76  && rel_y < 110) menu_hover_idx = 0;
            else if (rel_y >= 114 && rel_y < 148) menu_hover_idx = 1;
            else if (rel_y >= 152 && rel_y < 186) menu_hover_idx = 2;
            else if (rel_y >= 190 && rel_y < 224) menu_hover_idx = 3;
            else if (rel_y >= 228 && rel_y < 262) menu_hover_idx = 4;
            else if (rel_y >= 300 && rel_y < 334) menu_hover_idx = 5;
            else if (rel_y >= 360 && rel_y < 394) menu_hover_idx = 6;
            else if (rel_y >= 398)                menu_hover_idx = 7;
        }
    }
    
    /* 3. Sağ Tık Menüsü */
    if (context_menu_open) {
        int cx = context_menu_x, cy = context_menu_y;
        if (cx + CTX_W > (int)scr_w) cx = scr_w - CTX_W;
        if (cy + CTX_H > (int)scr_h) cy = scr_h - CTX_H;
        if (mouse_x >= cx && mouse_x < cx + CTX_W &&
            mouse_y >= cy && mouse_y < cy + CTX_H) {
            int rel_y = mouse_y - cy;
            if (rel_y >= 8 && rel_y < 40)       menu_hover_idx = 100;
            else if (rel_y >= 44 && rel_y < 76)  menu_hover_idx = 101;
            else if (rel_y >= 80 && rel_y < 112) menu_hover_idx = 102;
            else if (rel_y >= 116 && rel_y < 148) menu_hover_idx = 104;
            else if (rel_y >= 160 && rel_y < 192) menu_hover_idx = 103;
        }
    }
    
    prev_mouse_btn = mouse_btn;
    mouse_btn = btn;
    
    /* Sol tıklama algılama (basıldı → bırakıldı geçişi) */
    int clicked = (prev_mouse_btn & 1) && !(btn & 1);
    
    /* Sağ tıklama algılama */
    int right_clicked = (prev_mouse_btn & 2) && !(btn & 2);
    
    /* Taskbar yüksekliği */
    uint32_t tb_h = scr_h / 18;
    if (tb_h < 44) tb_h = 44;
    if (tb_h > 60) tb_h = 60;
    
    /* Paint uygulaması için basılı tutma (sürekli çizim) */
    if (btn & 1) {
        int active_id = wm_get_active();
        if (active_id >= 0) {
            struct Window* aw = wm_get_window(active_id);
            if (aw && aw->app_type == APP_PAINT && !aw->minimized) {
                if (mouse_x >= aw->x && mouse_x < aw->x + aw->w &&
                    mouse_y >= aw->y + 36 && mouse_y < aw->y + aw->h) {
                    paint_handle_mouse(aw, mouse_x, mouse_y, btn);
                }
            }
        }
    }
    
    /* WM sürükleme vs. işlemleri */
    wm_handle_mouse(mouse_x, mouse_y, btn, 0, 0);
    
    /* Sağ tıklama: Bağlam menüsü */
    if (right_clicked) {
        /* Masaüstü alanında mı? (taskbar ve pencereler dışında) */
        int on_desktop = 1;
        if (mouse_y >= (int)(scr_h - tb_h)) on_desktop = 0;
        
        /* Pencere üzerinde mi? */
        for (int i = wm_z_count - 1; i >= 0; i--) {
            struct Window* w = wm_get_window(wm_z_order[i]);
            if (w && w->active && !w->minimized) {
                if (mouse_x >= w->x && mouse_x < w->x + w->w &&
                    mouse_y >= w->y && mouse_y < w->y + w->h) {
                    on_desktop = 0;
                    break;
                }
            }
        }
        
        if (on_desktop) {
            context_menu_open = 1;
            context_menu_x = mouse_x;
            context_menu_y = mouse_y;
            start_menu_open = 0;
        }
        return;
    }
    
    if (!clicked) return;
    
    /* ---- SOL TIKLAMA İŞLEMLERİ ---- */
    
    /* Başlat menüsü tıklamaları */
    if (start_menu_open) {
        uint32_t mx_base = 10;
        uint32_t my_base = scr_h - tb_h - MENU_H - 8;
        
        if (mouse_x >= (int)mx_base && mouse_x <= (int)(mx_base + MENU_W) &&
            mouse_y >= (int)my_base && mouse_y <= (int)(my_base + MENU_H)) {
            
            /* Menü öğelerine tıklama — Y pozisyonuna göre */
            int rel_y = mouse_y - my_base;
            
            /* Uygulamalar kategorisi (y: 80 → 270) */
            if (rel_y >= 76 && rel_y < 110)  { wm_open(APP_TERMINAL, "Terminal"); start_menu_open = 0; return; }
            if (rel_y >= 114 && rel_y < 148) { notepad_init(); wm_open(APP_NOTEPAD, "Not Defteri"); start_menu_open = 0; return; }
            if (rel_y >= 152 && rel_y < 186) { calc_init(); wm_open(APP_CALCULATOR, "Hesap Makinesi"); start_menu_open = 0; return; }
            if (rel_y >= 190 && rel_y < 224) { filemgr_init(); wm_open(APP_FILEMGR, "Dosya Yoneticisi"); start_menu_open = 0; return; }
            if (rel_y >= 228 && rel_y < 262) { paint_init(); wm_open(APP_PAINT, "Boyama"); start_menu_open = 0; return; }
            
            /* Oyunlar (y: ~304) */
            if (rel_y >= 300 && rel_y < 334) { game_init_snake(); wm_open(APP_SNAKE, "Snake"); start_menu_open = 0; return; }
            
            /* Sistem (y: ~370+) */
            if (rel_y >= 360 && rel_y < 394) { wm_open(APP_SYSMON, "Sistem Monitoru"); start_menu_open = 0; return; }
            if (rel_y >= 398)                { __asm__ __volatile__("cli; hlt"); }
            
            return;
        }
        start_menu_open = 0;
        return;
    }
    
    /* Sağ tık menüsü tıklamaları */
    if (context_menu_open) {
        int x = context_menu_x;
        int y = context_menu_y;
        if (x + CTX_W > (int)scr_w) x = scr_w - CTX_W;
        if (y + CTX_H > (int)scr_h) y = scr_h - CTX_H;
        
        if (mouse_x >= x && mouse_x < x + CTX_W &&
            mouse_y >= y && mouse_y < y + CTX_H) {
            int rel = mouse_y - y;
            if (rel >= 8 && rel < 44)  { vfs_mkdir("YeniKlasor"); }
            if (rel >= 44 && rel < 80) { vfs_touch("yeni.txt"); }
            if (rel >= 80 && rel < 116) { wm_open(APP_TERMINAL, "Terminal"); }
            if (rel >= 116 && rel < 152) { 
                wallpaper_theme = (wallpaper_theme + 1) % 5; 
                gui_apply_theme_colors();
                wallpaper_cached = 0; 
            }
            if (rel >= 160 && rel < 196) { wm_open(APP_ABOUT, "Hakkinda"); }
        }
        context_menu_open = 0;
        return;
    }
    
    /* Başlat butonu tıklama */
    if (mouse_x >= 10 && mouse_x <= 110 &&
        mouse_y >= (int)(scr_h - tb_h + 6) && mouse_y <= (int)(scr_h - 6)) {
        start_menu_open = !start_menu_open;
        context_menu_open = 0;
        return;
    }
    
    /* Taskbar tab'larına tıklama */
    if (mouse_y >= (int)(scr_h - tb_h) && mouse_y < (int)scr_h) {
        int tab_x = 130;
        int tab_w = 160;
        for (int i = 0; i < wm_z_count; i++) {
            int id = wm_z_order[i];
            struct Window* w = wm_get_window(id);
            if (!w || !w->active) continue;
            
            if (mouse_x >= tab_x && mouse_x < tab_x + tab_w) {
                if (w->minimized) {
                    w->minimized = 0;
                }
                wm_bring_to_front(id);
                return;
            }
            tab_x += tab_w + 6;
        }
        return;
    }
    
    /* Masaüstü ikonlarına tıklama */
    int icon_spacing_x = 120;
    int icon_spacing_y = 110;
    int start_ix = 40;
    int start_iy = 60;
    int icon_size = 56;
    
    for (int i = 0; i < DESKTOP_ICON_COUNT; i++) {
        int col = i / 4;
        int row = i % 4;
        int ix = start_ix + col * icon_spacing_x;
        int iy = start_iy + row * icon_spacing_y;
        
        if (mouse_x >= ix && mouse_x < ix + icon_size &&
            mouse_y >= iy && mouse_y < iy + icon_size + 40) {
            
            struct DesktopIcon* icon = &desktop_icons[i];
            switch (icon->app_type) {
                case APP_TERMINAL:   wm_open(APP_TERMINAL, "Terminal"); break;
                case APP_NOTEPAD:    notepad_init(); wm_open(APP_NOTEPAD, "Not Defteri"); break;
                case APP_CALCULATOR: calc_init(); wm_open(APP_CALCULATOR, "Hesap Makinesi"); break;
                case APP_FILEMGR:    filemgr_init(); wm_open(APP_FILEMGR, "Dosya Yoneticisi"); break;
                case APP_SYSMON:     wm_open(APP_SYSMON, "Sistem Monitoru"); break;
                case APP_PAINT:      paint_init(); wm_open(APP_PAINT, "Boyama"); break;
                case APP_SNAKE:      game_init_snake(); wm_open(APP_SNAKE, "Snake"); break;
            }
            return;
        }
    }
    
    /* Pencere butonlarına tıklama (WM üzerinden) */
    wm_handle_mouse(mouse_x, mouse_y, btn, 1, 0);
    
    /* Hesap makinesi buton tıklamaları */
    int active_id = wm_get_active();
    if (active_id >= 0) {
        struct Window* aw = wm_get_window(active_id);
        if (aw && aw->app_type == APP_CALCULATOR) {
            calc_handle_click(aw, mouse_x, mouse_y);
        }
        if (aw && aw->app_type == APP_FILEMGR) {
            filemgr_handle_click(aw, mouse_x, mouse_y);
        }
        /* Notepad kaydet butonu */
        if (aw && aw->app_type == APP_NOTEPAD) {
            int save_x = aw->x + 5 + 8;
            int save_y = aw->y + 40 + 4;
            if (mouse_x >= save_x && mouse_x < save_x + 80 &&
                mouse_y >= save_y && mouse_y < save_y + 20) {
                notepad_save();
            }
        }
    }
    
    /* Menü dışına tıklayınca kapat */
    start_menu_open = 0;
    context_menu_open = 0;
}

/* ============================================================
 *  TERMINAL ARAYÜZÜ (Scroll Destekli)
 * ============================================================ */

void terminal_initialize(void) {
    term_c = term_r = 0;
    for (int i = 0; i < TERM_ROWS; i++)
        for (int j = 0; j < TERM_COLS; j++) {
            term_buffer[i][j] = 0;
            term_colors[i][j] = 0xE8E8F0;
        }
}

void terminal_set_color(uint32_t color) {
    term_current_fg = color;
}

static void terminal_scroll(void) {
    for (int r = 0; r < TERM_ROWS - 1; r++) {
        for (int c = 0; c < TERM_COLS; c++) {
            term_buffer[r][c] = term_buffer[r + 1][c];
            term_colors[r][c] = term_colors[r + 1][c];
        }
    }
    for (int c = 0; c < TERM_COLS; c++) {
        term_buffer[TERM_ROWS - 1][c] = 0;
        term_colors[TERM_ROWS - 1][c] = 0xE8E8F0;
    }
    term_r = TERM_ROWS - 1;
}

void terminal_putchar(char c) {
    if (c == '\n') {
        term_r++;
        term_c = 0;
        if (term_r >= TERM_ROWS) terminal_scroll();
        return;
    }
    if (c == '\b') {
        if (term_c > 0) {
            term_c--;
            term_buffer[term_r][term_c] = 0;
        }
        return;
    }
    if (term_r < TERM_ROWS && term_c < TERM_COLS) {
        term_buffer[term_r][term_c] = c;
        term_colors[term_r][term_c] = term_current_fg;
        term_c++;
        if (term_c >= TERM_COLS) {
            term_c = 0;
            term_r++;
            if (term_r >= TERM_ROWS) terminal_scroll();
        }
    }
}

void terminal_writestring(const char* s) {
    while (*s) terminal_putchar(*s++);
}
