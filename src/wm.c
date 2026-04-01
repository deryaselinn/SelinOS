#include "wm.h"
#include "string.h"

/* ============================================================
 *  SelinOS v3.5 — ÇOKLU PENCERE YÖNETİCİSİ
 *  Her uygulama bağımsız pencerede çalışır.
 *  Z-sıralamalı çizim, sürükleme, minimize/maximize.
 * ============================================================ */

/* GUI Çizim (gui.c'den) */
extern void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
extern void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
extern void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c1, uint32_t c2);
extern void gui_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color);
extern void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);
extern void gui_draw_char(char c, uint32_t x, uint32_t y, uint32_t fg);

/* Uygulama render fonksiyonları */
extern void terminal_render(struct Window* w);
extern void notepad_render(struct Window* w);
extern void calc_render(struct Window* w);
extern void filemgr_render(struct Window* w);
extern void sysmon_render(struct Window* w);
extern void paint_render(struct Window* w);
extern void game_render(uint32_t wx, uint32_t wy, uint32_t ww, uint32_t wh);
extern int  game_is_active(void);

/* Pencere Havuzu */
static struct Window windows[MAX_WINDOWS];

/* Z-order (çizim sırası: z_order[0] en arkada, z_order[z_count-1] en önde) */
int wm_z_order[MAX_WINDOWS];
int wm_z_count = 0;

/* Ekran boyutu */
static uint32_t sw = 1920, sh = 1080;

/* Renk sabitleri (SelinOS Vista Aero) */
#define C_WIN_BG      0x051015
#define C_TITLEBAR    0x224466
#define C_TITLEBAR2   0x0B1A2A
#define C_BORDER      0x5080A0
#define C_TEXT        0xFFFFFF
#define C_RED         0xFF4444
#define C_YELLOW      0xFFDD00
#define C_GREEN       0x00D4FF
#define C_ACCENT      0x22CCFF

/* ============================================================ */

void wm_init(uint32_t screen_w, uint32_t screen_h) {
    sw = screen_w;
    sh = screen_h;
    wm_z_count = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        windows[i].active = 0;
        windows[i].app_type = APP_NONE;
    }
}

int wm_open(int app_type, const char* title) {
    /* Aynı türden pencere zaten açıksa onu öne getir */
    int existing = wm_find_by_type(app_type);
    if (existing >= 0) {
        windows[existing].minimized = 0;
        wm_bring_to_front(existing);
        return existing;
    }
    
    /* Boş slot bul */
    int id = -1;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        if (!windows[i].active) { id = i; break; }
    }
    if (id < 0) return -1;  /* Pencere limiti doldu */
    
    struct Window* w = &windows[id];
    w->active = 1;
    w->minimized = 0;
    w->maximized = 0;
    w->is_dragging = 0;
    w->app_type = app_type;
    strcpy(w->title, title);
    
    /* Responsive varsayılan boyut */
    w->w = sw * 45 / 100;
    w->h = sh * 55 / 100;
    
    /* Hesap makinesi daha küçük */
    if (app_type == APP_CALCULATOR) {
        w->w = sw * 22 / 100;
        w->h = sh * 52 / 100;
    }
    /* Hakkında penceresi */
    if (app_type == APP_ABOUT) {
        w->w = sw * 30 / 100;
        w->h = sh * 40 / 100;
    }
    
    /* Cascade pozisyon (her pencere 30px kaydırılır) */
    int offset = (wm_z_count % 5) * 30;
    w->x = sw * 20 / 100 + offset;
    w->y = sh * 10 / 100 + offset;
    
    /* Z-order'a ekle (en öne) */
    wm_z_order[wm_z_count++] = id;
    
    return id;
}

void wm_close(int id) {
    if (id < 0 || id >= MAX_WINDOWS) return;
    windows[id].active = 0;
    windows[id].app_type = APP_NONE;
    
    /* Z-order'dan çıkar */
    int found = 0;
    for (int i = 0; i < wm_z_count; i++) {
        if (wm_z_order[i] == id) found = 1;
        if (found && i + 1 < wm_z_count) {
            wm_z_order[i] = wm_z_order[i + 1];
        }
    }
    if (found) wm_z_count--;
}

void wm_minimize(int id) {
    if (id < 0 || id >= MAX_WINDOWS) return;
    windows[id].minimized = 1;
}

void wm_maximize(int id) {
    if (id < 0 || id >= MAX_WINDOWS) return;
    struct Window* w = &windows[id];
    if (!w->maximized) {
        w->old_x = w->x; w->old_y = w->y;
        w->old_w = w->w; w->old_h = w->h;
        w->x = 0; w->y = 0;
        w->w = sw; w->h = sh - sh / 18;
        w->maximized = 1;
    } else {
        w->x = w->old_x; w->y = w->old_y;
        w->w = w->old_w; w->h = w->old_h;
        w->maximized = 0;
    }
}

void wm_bring_to_front(int id) {
    if (id < 0 || id >= MAX_WINDOWS) return;
    /* Z-order'dan çıkar ve en sona (en öne) ekle */
    int found = 0;
    for (int i = 0; i < wm_z_count; i++) {
        if (wm_z_order[i] == id) found = 1;
        if (found && i + 1 < wm_z_count) {
            wm_z_order[i] = wm_z_order[i + 1];
        }
    }
    if (found) {
        wm_z_order[wm_z_count - 1] = id;
    }
}

int wm_get_active(void) {
    /* En öndeki (minimize edilmemiş) pencere */
    for (int i = wm_z_count - 1; i >= 0; i--) {
        int id = wm_z_order[i];
        if (windows[id].active && !windows[id].minimized) return id;
    }
    return -1;
}

int wm_get_window_count(void) {
    int count = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        if (windows[i].active) count++;
    }
    return count;
}

struct Window* wm_get_window(int id) {
    if (id < 0 || id >= MAX_WINDOWS) return 0;
    return &windows[id];
}

int wm_find_by_type(int app_type) {
    for (int i = 0; i < MAX_WINDOWS; i++) {
        if (windows[i].active && windows[i].app_type == app_type) return i;
    }
    return -1;
}

/* ============================================================
 *  PENCERE RENDER (Tek bir pencereyi çiz)
 * ============================================================ */
static void wm_render_window(int id) {
    struct Window* w = &windows[id];
    if (!w->active || w->minimized) return;
    
    int tb_h = 36;  /* Başlık çubuğu yüksekliği */
    
    /* === UYGULAMA BAZLI RENK SEÇİMİ === */
    uint32_t titlebar1, titlebar2, border, content_bg, accent;
    switch (w->app_type) {
        case APP_TERMINAL:   /* Hacker Siyahı & Neon Pembe */
            titlebar1 = 0x1A0A1A; titlebar2 = 0x0D050D;
            border = 0xFF6EC7; content_bg = 0x050505; accent = 0xFF6EC7;
            break;
        case APP_NOTEPAD:    /* Kagit Beyazi & Lacivert */
            titlebar1 = 0x2A3A5A; titlebar2 = 0x1A2A40;
            border = 0x4488CC; content_bg = 0xF0EDE4; accent = 0x3366AA;
            break;
        case APP_CALCULATOR: /* Metalik Gri & Turuncu */
            titlebar1 = 0x3A3A3A; titlebar2 = 0x222222;
            border = 0xFF8800; content_bg = 0x1A1A1A; accent = 0xFF8800;
            break;
        case APP_FILEMGR:    /* Klasik Mavi & Sari */
            titlebar1 = 0x1A3A6A; titlebar2 = 0x0D1A30;
            border = 0xFFCC00; content_bg = 0x0C162A; accent = 0x5599FF;
            break;
        case APP_SYSMON:     /* Gece Mavisi & Cyan */
            titlebar1 = 0x0A2040; titlebar2 = 0x051020;
            border = 0x00D4FF; content_bg = 0x060E18; accent = 0x00D4FF;
            break;
        case APP_SNAKE:      /* Orman Yeşili */
            titlebar1 = 0x0A3A0A; titlebar2 = 0x051A05;
            border = 0x00CC44; content_bg = 0x050F05; accent = 0x00FF55;
            break;
        case APP_PAINT:      /* Palet Grisi & Gokkusagi */
            titlebar1 = 0x3A2A3A; titlebar2 = 0x201520;
            border = 0xCC44FF; content_bg = 0x141014; accent = 0xCC44FF;
            break;
        case APP_ABOUT:      /* Premium Mor */
            titlebar1 = 0x3A1A5A; titlebar2 = 0x200A30;
            border = 0xBD5FFF; content_bg = 0x0E001A; accent = 0xBD5FFF;
            break;
        default:             /* Varsayilan Vista Aero */
            titlebar1 = C_TITLEBAR; titlebar2 = C_TITLEBAR2;  /* Aero camgöbeği/mavi gradient */
            border = C_BORDER; content_bg = 0x0E0E18; accent = C_ACCENT;
            break;
    }
    
    /* Gölge */
    gui_draw_rounded_rect(w->x + 4, w->y + 4, w->w, w->h, 10, 0x00000A);
    
    /* Pencere gövdesi */
    gui_draw_rounded_rect(w->x, w->y, w->w, w->h, 10, content_bg);
    
    /* Üst kenar highlight */
    gui_draw_line_h(w->x + 10, w->y, w->w - 20, border);
    
    /* Başlık çubuğu (gradient) */
    gui_draw_gradient(w->x + 1, w->y + 1, w->w - 2, tb_h, titlebar1, titlebar2);
    
    /* Aktif pencere vurgusu */
    int is_front = (wm_z_count > 0 && wm_z_order[wm_z_count - 1] == id);
    if (is_front) {
        gui_draw_line_h(w->x + 1, w->y + 1, w->w - 2, accent);
    }
    
    /* Pencere başlığı (Sola dayalı, Aero tarzı) */
    gui_draw_string(w->title, w->x + 12, w->y + 10, is_front ? C_TEXT : 0x808098);

    /* Windows Aero Sağ Üst Butonları */
    int btn_h = 24;
    int btn_w = 36;
    int close_x = w->x + w->w - btn_w - 6;
    int max_x   = close_x - btn_w - 2;
    int min_x   = max_x - btn_w - 2;
    int btn_y   = w->y + 6;

    /* Mimimize (Mavi Cam) */
    gui_draw_rounded_rect(min_x, btn_y, btn_w, btn_h, 4, 0x1A405A);
    gui_draw_gradient(min_x + 1, btn_y + 1, btn_w - 2, btn_h / 2, 0x336688, 0x1A405A); /* Aero yansıma */
    gui_draw_string("_", min_x + 10, btn_y + 2, 0xFFFFFF);

    /* Maximize (Mavi Cam) */
    gui_draw_rounded_rect(max_x, btn_y, btn_w, btn_h, 4, 0x1A405A);
    gui_draw_gradient(max_x + 1, btn_y + 1, btn_w - 2, btn_h / 2, 0x336688, 0x1A405A);
    gui_draw_rect(max_x + 12, btn_y + 6, 12, 10, 0x1A405A);
    gui_draw_line_h(max_x + 12, btn_y + 6, 12, 0xFFFFFF);
    gui_draw_line_h(max_x + 12, btn_y + 15, 12, 0xFFFFFF);
    for(int k=6; k<=15; k++){ gui_draw_pixel(max_x+12, btn_y+k, 0xFFFFFF); gui_draw_pixel(max_x+23, btn_y+k, 0xFFFFFF); }

    /* Kapat (Kırmızı Cam - Vista tarzı uzun kırmızı glow) */
    gui_draw_rounded_rect(close_x, btn_y, btn_w, btn_h, 4, 0xAA2222);
    gui_draw_gradient(close_x + 1, btn_y + 1, btn_w - 2, btn_h / 2, 0xEE5555, 0xAA2222);
    gui_draw_string("X", close_x + 10, btn_y + 5, 0xFFFFFF);
    
    /* İçerik alanı ayırıcı */
    gui_draw_line_h(w->x + 5, w->y + tb_h + 1, w->w - 10, border);
    
    /* İçerik alanı arkaplanı */
    gui_draw_rect(w->x + 1, w->y + tb_h + 2, w->w - 2, w->h - tb_h - 12, content_bg);
    
    /* Uygulama içeriğini çiz */
    switch (w->app_type) {
        case APP_TERMINAL:
            terminal_render(w);
            break;
        case APP_NOTEPAD:
            notepad_render(w);
            break;
        case APP_CALCULATOR:
            calc_render(w);
            break;
        case APP_FILEMGR:
            filemgr_render(w);
            break;
        case APP_SYSMON:
            sysmon_render(w);
            break;
        case APP_SNAKE:
            game_render(w->x, w->y, w->w, w->h);
            break;
        case APP_PAINT:
            paint_render(w);
            break;
        case APP_ABOUT: {
            /* Hakkında penceresi — SelinOS v3.5 PRO Aurora */
            uint32_t cx = w->x + 30;
            uint32_t cy = w->y + 60;
            gui_draw_string("SelinOS v3.5", cx, cy, C_ACCENT);
            gui_draw_string("Modern Isletim Sistemi", cx, cy + 40, C_TEXT);
            gui_draw_string("Kernel: SelinOS Kernel C", cx, cy + 80, 0x997AAA);
            gui_draw_string("Arch: i386 (x86 32-bit)", cx, cy + 110, 0x997AAA);
            gui_draw_string("GUI: Aurora v2 Engine", cx, cy + 140, 0x997AAA);
            gui_draw_string("Boot: Multiboot Aurora", cx, cy + 170, 0x997AAA);
            gui_draw_string("Gelistirici: Selin", cx, cy + 210, 0xBD5FFF);
            break;
        }
    }
}

/* Tüm pencereleri z-sırasına göre çiz */
void wm_render_all(void) {
    for (int i = 0; i < wm_z_count; i++) {
        wm_render_window(wm_z_order[i]);
    }
}

/* ============================================================
 *  FARE GİRDİ İŞLEYİCİSİ (Tüm Pencereler)
 * ============================================================ */
void wm_handle_mouse(int mx, int my, int btn, int clicked, int right_clicked) {
    (void)right_clicked;
    
    /* Basılı tutma: Sürükleme işlemi */
    if (btn & 1) {
        /* Sürükleme devam ediyor mu? */
        for (int i = 0; i < MAX_WINDOWS; i++) {
            if (windows[i].is_dragging) {
                windows[i].x = mx - windows[i].drag_ox;
                windows[i].y = my - windows[i].drag_oy;
                /* Ekran dışı engelle */
                if (windows[i].y < 0) windows[i].y = 0;
                return;
            }
        }
        
        /* Yeni sürükleme başlat (en öndeki pencereden kontrol et) */
        for (int i = wm_z_count - 1; i >= 0; i--) {
            int id = wm_z_order[i];
            struct Window* w = &windows[id];
            if (!w->active || w->minimized) continue;
            
            /* Başlık çubuğundaysa (butonlar hariç) */
            if (mx > w->x + 80 && mx < w->x + w->w &&
                my > w->y && my < w->y + 36) {
                w->is_dragging = 1;
                w->drag_ox = mx - w->x;
                w->drag_oy = my - w->y;
                wm_bring_to_front(id);
                return;
            }
            
            /* Pencere alanındaysa (tıklama yutulur, aşağıdaki pencereler etkilenmez) */
            if (mx >= w->x && mx < w->x + w->w &&
                my >= w->y && my < w->y + w->h) {
                break;
            }
        }
    } else {
        /* Tuş bırakıldığında tüm sürüklemeleri durdur */
        for (int i = 0; i < MAX_WINDOWS; i++) {
            windows[i].is_dragging = 0;
        }
    }
    
    /* Tıklama işlemleri */
    if (clicked) {
        /* En öndeki pencerenin butonlarını kontrol et */
        for (int i = wm_z_count - 1; i >= 0; i--) {
            int id = wm_z_order[i];
            struct Window* w = &windows[id];
            if (!w->active || w->minimized) continue;
            
            /* Pencere alanı içinde mi? */
            if (mx < w->x || mx > w->x + w->w ||
                my < w->y || my > w->y + w->h) continue;
            
            /* Öne getir */
            if (id != wm_z_order[wm_z_count - 1]) {
                wm_bring_to_front(id);
            }
            
            /* Başlık çubuğu içindeki butonlar mı? */
            if (my >= w->y + 6 && my <= w->y + 30) {
                int btn_w = 36;
                int close_x = w->x + w->w - btn_w - 6;
                int max_x   = close_x - btn_w - 2;
                int min_x   = max_x - btn_w - 2;

                /* Kapat butonu */
                if (mx >= close_x && mx <= close_x + btn_w) {
                    wm_close(id);
                    return;
                }
                /* Maximize butonu */
                if (mx >= max_x && mx <= max_x + btn_w) {
                    wm_maximize(id);
                    return;
                }
                /* Minimize butonu */
                if (mx >= min_x && mx <= min_x + btn_w) {
                    wm_minimize(id);
                    return;
                }
            }
            
            return;  /* Herhangi bir pencere tıklamayı yakaladı ve öne geldi */
        }
    }
}
