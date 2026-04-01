#ifndef WM_H
#define WM_H

#include <stdint.h>

/* ============================================================
 *  SelinOS v3.0 — Çoklu Pencere Yöneticisi (Window Manager)
 *  8 bağımsız pencere, z-sıralaması, sürükleme, min/max
 * ============================================================ */

#define MAX_WINDOWS  8

/* Uygulama Türleri */
#define APP_NONE       -1
#define APP_TERMINAL    0
#define APP_NOTEPAD     1
#define APP_CALCULATOR  2
#define APP_FILEMGR     3
#define APP_SYSMON      4
#define APP_SNAKE       5
#define APP_PAINT       6
#define APP_ABOUT       7

/* Pencere Yapısı */
struct Window {
    int active;              /* Pencere aktif mi */
    int x, y, w, h;         /* Konum ve boyut */
    char title[48];          /* Başlık */
    int minimized;
    int maximized;
    int old_x, old_y, old_w, old_h; /* Restore için */
    int is_dragging;
    int drag_ox, drag_oy;
    int app_type;            /* APP_TERMINAL, APP_NOTEPAD vs. */
};

/* Window Manager API */
void wm_init(uint32_t screen_w, uint32_t screen_h);
int  wm_open(int app_type, const char* title);  /* Yeni pencere aç, ID döner */
void wm_close(int id);                          /* Pencere kapat */
void wm_minimize(int id);                       /* Minimize */
void wm_maximize(int id);                       /* Maximize / Restore */
void wm_bring_to_front(int id);                 /* Öne getir */
int  wm_get_active(void);                       /* En öndeki pencere ID'si */
int  wm_get_window_count(void);                 /* Açık pencere sayısı */
struct Window* wm_get_window(int id);            /* Pencere pointer al */
int  wm_find_by_type(int app_type);             /* Türe göre pencere bul */

/* Render ve Input */
void wm_render_all(void);                       /* Tüm pencereleri çiz */
void wm_handle_mouse(int mx, int my, int btn, int clicked, int right_clicked);

/* Z-order (çizim sırası) */
extern int wm_z_order[MAX_WINDOWS];
extern int wm_z_count;

#endif
