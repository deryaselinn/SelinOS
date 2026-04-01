#include "filemgr.h"
#include "string.h"
#include "vfs.h"

extern void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
extern void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
extern void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c1, uint32_t c2);
extern void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style);
extern void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);

#define FONT_STYLE_BOLD 2

extern struct vfs_node root;
extern struct vfs_node* current_dir;

/* ============================================================
 *  SelinOS DOSYA YÖNETİCİSİ v3.0
 *  Fare ile tıklanabilir dosya/klasör gezgini
 * ============================================================ */

static struct vfs_node* fm_dir = 0;  /* Dosya yöneticisinin aktif dizini */
static int fm_selected = -1;         /* Seçili öğe index'i */
static int fm_scroll = 0;

void filemgr_init(void) {
    fm_dir = &root;
    fm_selected = -1;
    fm_scroll = 0;
}

/* Dosya yöneticisinde yol gösterimi oluştur */
static void fm_get_path(char* buf, int max) {
    struct vfs_node* path[16];
    int depth = 0;
    struct vfs_node* n = fm_dir;
    
    while (n != n->parent && depth < 16) {
        path[depth++] = n;
        n = n->parent;
    }
    path[depth++] = &root;
    
    buf[0] = '/';
    buf[1] = '\0';
    for (int i = depth - 1; i >= 0; i--) {
        strcat(buf, path[i]->name);
        if (i > 0) strcat(buf, "/");
    }
}

void filemgr_handle_click(struct Window* w, int mx, int my) {
    int toolbar_y = w->y + 42;
    int content_y = toolbar_y + 36;
    int item_h = 36;
    int pad = 12;
    
    /* Araç çubuğu butonları */
    if (my >= toolbar_y && my < toolbar_y + 30) {
        int bx = w->x + pad;
        
        /* Geri butonu */
        if (mx >= bx && mx < bx + 64) {
            if (fm_dir != fm_dir->parent) {
                fm_dir = fm_dir->parent;
                fm_selected = -1;
                fm_scroll = 0;
            }
            return;
        }
        bx += 72;
        
        /* Ana dizin butonu */
        if (mx >= bx && mx < bx + 64) {
            fm_dir = &root;
            fm_selected = -1;
            fm_scroll = 0;
            return;
        }
        bx += 72;
        
        /* Yeni Klasör butonu */
        if (mx >= bx && mx < bx + 96) {
            vfs_mkdir("YeniKlasor");
            return;
        }
        bx += 104;
        
        /* Yeni Dosya butonu */
        if (mx >= bx && mx < bx + 96) {
            vfs_touch("yeni.txt");
            return;
        }
        bx += 104;
        
        /* Sil butonu */
        if (mx >= bx && mx < bx + 64) {
            if (fm_selected >= 0 && fm_selected < fm_dir->child_count) {
                vfs_rm(fm_dir->children[fm_selected]->name);
                fm_selected = -1;
            }
            return;
        }
        return;
    }
    
    /* Dosya/klasör listesine tıklama */
    if (my >= content_y) {
        int idx = (my - content_y) / item_h + fm_scroll;
        if (idx >= 0 && idx < fm_dir->child_count) {
            if (fm_selected == idx) {
                /* Çift tıklama simülasyonu: aynı öğeye tekrar tıklama */
                if (fm_dir->children[idx]->is_dir) {
                    fm_dir = fm_dir->children[idx];
                    fm_selected = -1;
                    fm_scroll = 0;
                }
                /* Dosya ise notepad'de açılabilir (TODO: wm entegrasyonu) */
            } else {
                fm_selected = idx;
            }
        }
    }
}

void filemgr_render(struct Window* w) {
    uint32_t cx = w->x + 5;
    uint32_t cy = w->y + 40;
    uint32_t cw = w->w - 10;
    int pad = 12;
    
    /* Araç çubuğu (Aero Glass Açık Menü / Explorer Stili) */
    gui_draw_gradient(cx, cy, cw, 34, 0xDDEEFF, 0xBBDDFF);
    gui_draw_line_h(cx, cy + 34, cw, 0x88AADD);
    
    int bx = cx + pad;
    /* Geri */
    gui_draw_rounded_rect(bx, cy + 4, 64, 26, 4, 0x88AADD);
    gui_draw_gradient(bx + 1, cy + 5, 62, 13, 0xDDEEFF, 0x88AADD);
    gui_draw_string_styled("<-", bx + 18, cy + 8, 0x002244, FONT_STYLE_BOLD);
    bx += 72;
    
    /* Ana */
    gui_draw_rounded_rect(bx, cy + 4, 64, 26, 4, 0x88AADD);
    gui_draw_gradient(bx + 1, cy + 5, 62, 13, 0xDDEEFF, 0x88AADD);
    gui_draw_string_styled("Ana", bx + 8, cy + 8, 0x002244, FONT_STYLE_BOLD);
    bx += 72;
    
    /* Yeni Klasör */
    gui_draw_rounded_rect(bx, cy + 4, 100, 26, 4, 0x55CC88);
    gui_draw_gradient(bx + 1, cy + 5, 98, 13, 0x99EEBB, 0x55CC88);
    gui_draw_string_styled("+Klas", bx + 12, cy + 8, 0x004422, FONT_STYLE_BOLD);
    bx += 108;
    
    /* Yeni Dosya */
    gui_draw_rounded_rect(bx, cy + 4, 100, 26, 4, 0x66AAEE);
    gui_draw_gradient(bx + 1, cy + 5, 98, 13, 0xAADDFF, 0x66AAEE);
    gui_draw_string_styled("+Dosya", bx + 10, cy + 8, 0x002244, FONT_STYLE_BOLD);
    bx += 108;
    
    /* Sil */
    gui_draw_rounded_rect(bx, cy + 4, 70, 26, 4, 0xDD7777);
    gui_draw_gradient(bx + 1, cy + 5, 68, 13, 0xFFBBBB, 0xDD7777);
    gui_draw_string_styled("Sil", bx + 15, cy + 8, 0x440000, FONT_STYLE_BOLD);
    
    /* Yol çubuğu (breadcrumb - Aero Adres Çubuğu) */
    uint32_t path_y = cy + 36;
    gui_draw_rect(cx, path_y, cw, 30, 0xEBF5FF);
    gui_draw_line_h(cx + 5, path_y + 26, cw - 10, 0xAACCDD);
    char path_buf[128];
    fm_get_path(path_buf, 128);
    gui_draw_string_styled(path_buf, cx + 15, path_y + 6, 0x004466, FONT_STYLE_BOLD);
    
    /* Dosya listesi (Beyaz Liste Alanı) */
    uint32_t list_y = path_y + 30;
    int item_h = 36;
    int visible = (w->h - (list_y - w->y) - 20) / item_h;
    
    /* Liste Arkaplanı */
    gui_draw_rect(cx, list_y, cw, w->h - (list_y - w->y) - 5, 0xF8FBFD);
    
    for (int i = 0; i < visible && (i + fm_scroll) < fm_dir->child_count; i++) {
        int idx = i + fm_scroll;
        struct vfs_node* child = fm_dir->children[idx];
        uint32_t iy = list_y + i * item_h;
        
        /* Seçili satır vurgusu (Aero Select Mavi) */
        if (idx == fm_selected) {
            gui_draw_rounded_rect(cx + 4, iy + 2, cw - 8, item_h - 4, 4, 0x99CCFF);
            gui_draw_rect(cx + 6, iy + 4, cw - 12, item_h - 8, 0xCCE8FF);
        }
        
        /* İkonlar Vista Stili */
        if (child->is_dir) {
            /* Klasör ikonu (Açık Sarı Vista Klasörü) */
            gui_draw_rounded_rect(cx + 14, iy + 8, 28, 22, 3, 0xDDAA22);
            gui_draw_rounded_rect(cx + 15, iy + 9, 26, 20, 2, 0xFFDD55);
            gui_draw_rect(cx + 16, iy + 5, 14, 6, 0xCC9911);
        } else {
            /* Dosya ikonu (Beyaz Kağıt, Mavi Hat) */
            gui_draw_rect(cx + 16, iy + 6, 22, 26, 0x88AADD);
            gui_draw_rect(cx + 17, iy + 7, 20, 24, 0xFFFFFF);
            gui_draw_rect(cx + 20, iy + 13, 14, 2, 0xAABBCC);
            gui_draw_rect(cx + 20, iy + 18, 10, 2, 0xAABBCC);
            gui_draw_rect(cx + 20, iy + 23, 14, 2, 0xAABBCC);
        }
        
        /* Dosya/Klasör Adı FONT_STYLE_BOLD */
        gui_draw_string_styled(child->name, cx + 55, iy + 9, child->is_dir ? 0x221100 : 0x112233, FONT_STYLE_BOLD);
        
        /* Dosya Boyutu ve Türü */
        if (!child->is_dir) {
            char size_str[16];
            if (child->data_len < 1024) {
                int_to_str(child->data_len, size_str);
                strcat(size_str, " B");
            } else {
                int_to_str(child->data_len / 1024, size_str);
                strcat(size_str, " KB");
            }
            gui_draw_string_styled(size_str, cx + cw - 250, iy + 9, 0x557799, FONT_STYLE_BOLD);
        }
        
        gui_draw_string(child->is_dir ? "Klasor" : "Dosya", cx + cw - 120, iy + 10, 0x608090);
    }
    
    /* Boş klasör */
    if (fm_dir->child_count == 0) {
        gui_draw_string_styled("(Bos klasor)", cx + 50, list_y + 25, 0x88AADD, FONT_STYLE_BOLD);
    }
}
