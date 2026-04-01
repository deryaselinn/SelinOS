#include "notepad.h"
#include "string.h"
#include "vfs.h"

extern void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
extern void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
extern void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style);
extern void gui_draw_char(char c, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_char_styled(char c, uint32_t x, uint32_t y, uint32_t fg, int style);
extern void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);
extern void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c1, uint32_t c2);
extern uint32_t timer_get_ticks(void);

#define FONT_STYLE_REGULAR  0
#define FONT_STYLE_BOLD     2
#define FONT_STYLE_ITALIC   3

/* ============================================================
 *  SelinOS NOT DEFTERİ v3.5
 *  Aurora Edition: Çok satırlı metin işleme ve lila tema.
 * ============================================================ */

static char np_buffer[NP_MAX_ROWS][NP_MAX_COLS];
static int np_cursor_row = 0;
static int np_cursor_col = 0;
static int np_total_rows = 1;
static char np_filename[32] = "yeni.txt";
static int np_modified = 0;
static int np_scroll_offset = 0;

void notepad_init(void) {
    np_cursor_row = 0;
    np_cursor_col = 0;
    np_total_rows = 1;
    np_modified = 0;
    np_scroll_offset = 0;
    strcpy(np_filename, "yeni.txt");
    for (int r = 0; r < NP_MAX_ROWS; r++)
        for (int c = 0; c < NP_MAX_COLS; c++)
            np_buffer[r][c] = 0;
}

void notepad_open_file(const char* filename) {
    notepad_init();
    strcpy(np_filename, filename);
    
    /* VFS'den dosya oku */
    extern struct vfs_node* current_dir;
    for (int i = 0; i < current_dir->child_count; i++) {
        struct vfs_node* child = current_dir->children[i];
        if (!child->is_dir && strcmp(child->name, filename) == 0) {
            /* Dosya içeriğini satırlara böl */
            int r = 0, c = 0;
            for (int j = 0; j < child->data_len && r < NP_MAX_ROWS; j++) {
                if (child->data[j] == '\n') {
                    r++; c = 0;
                } else if (c < NP_MAX_COLS - 1) {
                    np_buffer[r][c++] = child->data[j];
                }
            }
            np_total_rows = r + 1;
            break;
        }
    }
}

void notepad_save(void) {
    /* Buffer'ı birleştirip VFS dosyasına yaz */
    char content[256];
    int pos = 0;
    
    for (int r = 0; r < np_total_rows && pos < 250; r++) {
        for (int c = 0; c < NP_MAX_COLS && np_buffer[r][c] && pos < 250; c++) {
            content[pos++] = np_buffer[r][c];
        }
        if (r < np_total_rows - 1 && pos < 250) {
            content[pos++] = '\n';
        }
    }
    content[pos] = '\0';
    
    vfs_write(np_filename, content);
    np_modified = 0;
}

void notepad_handle_key(char c, int special_key) {
    /* Özel tuşlar (ok tuşları) */
    if (special_key == 1) { /* UP */
        if (np_cursor_row > 0) np_cursor_row--;
    } else if (special_key == 2) { /* DOWN */
        if (np_cursor_row < np_total_rows - 1) np_cursor_row++;
    } else if (special_key == 3) { /* LEFT */
        if (np_cursor_col > 0) np_cursor_col--;
    } else if (special_key == 4) { /* RIGHT */
        if (np_cursor_col < NP_MAX_COLS - 1 && np_buffer[np_cursor_row][np_cursor_col])
            np_cursor_col++;
    } else if (c == '\n') {
        /* Yeni satır */
        if (np_total_rows < NP_MAX_ROWS) {
            /* Mevcut satırların altını kaydır */
            for (int r = np_total_rows; r > np_cursor_row + 1; r--) {
                for (int cc = 0; cc < NP_MAX_COLS; cc++)
                    np_buffer[r][cc] = np_buffer[r-1][cc];
            }
            /* Yeni satırı temizle */
            for (int cc = 0; cc < NP_MAX_COLS; cc++)
                np_buffer[np_cursor_row + 1][cc] = 0;
            /* İmleçten sonrasını yeni satıra taşı */
            int dest = 0;
            for (int cc = np_cursor_col; cc < NP_MAX_COLS && np_buffer[np_cursor_row][cc]; cc++) {
                np_buffer[np_cursor_row + 1][dest++] = np_buffer[np_cursor_row][cc];
                np_buffer[np_cursor_row][cc] = 0;
            }
            np_total_rows++;
            np_cursor_row++;
            np_cursor_col = 0;
            np_modified = 1;
        }
    } else if (c == '\b') {
        /* Backspace */
        if (np_cursor_col > 0) {
            np_cursor_col--;
            /* Karakterleri sola kaydır */
            for (int cc = np_cursor_col; cc < NP_MAX_COLS - 1; cc++)
                np_buffer[np_cursor_row][cc] = np_buffer[np_cursor_row][cc + 1];
            np_buffer[np_cursor_row][NP_MAX_COLS - 1] = 0;
            np_modified = 1;
        } else if (np_cursor_row > 0) {
            /* Satır başında backspace: üst satıra birleştir */
            int prev_len = strlen(np_buffer[np_cursor_row - 1]);
            np_cursor_col = prev_len;
            /* Mevcut satırı üst satıra ekle */
            for (int cc = 0; cc < NP_MAX_COLS && np_buffer[np_cursor_row][cc]; cc++) {
                if (prev_len + cc < NP_MAX_COLS - 1)
                    np_buffer[np_cursor_row - 1][prev_len + cc] = np_buffer[np_cursor_row][cc];
            }
            /* Alt satırları yukarı kaydır */
            for (int r = np_cursor_row; r < np_total_rows - 1; r++) {
                for (int cc = 0; cc < NP_MAX_COLS; cc++)
                    np_buffer[r][cc] = np_buffer[r + 1][cc];
            }
            /* Son satırı temizle */
            for (int cc = 0; cc < NP_MAX_COLS; cc++)
                np_buffer[np_total_rows - 1][cc] = 0;
            np_total_rows--;
            np_cursor_row--;
            np_modified = 1;
        }
    } else if (c >= 32 && c <= 126) {
        /* Normal karakter ekle */
        if (np_cursor_col < NP_MAX_COLS - 2) {
            /* Sağa kaydır */
            for (int cc = NP_MAX_COLS - 2; cc > np_cursor_col; cc--)
                np_buffer[np_cursor_row][cc] = np_buffer[np_cursor_row][cc - 1];
            np_buffer[np_cursor_row][np_cursor_col] = c;
            np_cursor_col++;
            np_modified = 1;
        }
    }
    
    /* Scroll offset ayarla */
    int visible_rows = 12;
    if (np_cursor_row < np_scroll_offset) np_scroll_offset = np_cursor_row;
    if (np_cursor_row >= np_scroll_offset + visible_rows)
        np_scroll_offset = np_cursor_row - visible_rows + 1;
}

void notepad_render(struct Window* w) {
    uint32_t cx = w->x + 5;
    uint32_t cy = w->y + 40;
    uint32_t cw = w->w - 10;
    uint32_t ch = w->h - 55;
    
    /* Araç çubuğu (Vista Ribbon Açık Gri) */
    gui_draw_gradient(cx, cy, cw, 30, 0xEEF4FA, 0xDDE8F2);
    gui_draw_line_h(cx, cy + 30, cw, 0xAABBCC);
    
    /* Kaydet Butonu (Aero Glass) */
    gui_draw_rounded_rect(cx + 8, cy + 4, 80, 22, 4, 0x88AADD);
    gui_draw_gradient(cx + 9, cy + 5, 78, 11, 0xDDEEFF, 0x88AADD);
    gui_draw_string_styled("Kaydet", cx + 14, cy + 6, 0x002244, FONT_STYLE_BOLD);
    
    /* Dosya adı */
    gui_draw_string_styled(np_filename, cx + 110, cy + 6, 0x004466, FONT_STYLE_ITALIC);
    if (np_modified) gui_draw_string("*", cx + 100, cy + 6, 0xDD4444);
    
    /* Metin alanı arkaplanı (Beyaz Kağıt) */
    uint32_t text_y = cy + 34;
    gui_draw_rect(cx, text_y, cw, ch - 34, 0xFCFCFC);
    
    /* Satır numarası alanı (Açık Gri) */
    uint32_t ln_w = 44;
    gui_draw_rect(cx, text_y, ln_w, ch - 34, 0xEEF0F2);
    gui_draw_rect(cx + ln_w, text_y, 1, ch - 34, 0xCCDDEE);
    
    /* Metin satırlarını çiz */
    int visible_rows = (ch - 34) / 34;
    if (visible_rows > NP_MAX_ROWS) visible_rows = NP_MAX_ROWS;
    
    for (int r = 0; r < visible_rows; r++) {
        int actual_row = r + np_scroll_offset;
        if (actual_row >= NP_MAX_ROWS) break;
        
        uint32_t row_y = text_y + 4 + r * 34;
        
        /* Aktif satır vurgusu (Aero Açık Mavi) */
        if (actual_row == np_cursor_row) {
            gui_draw_rect(cx + ln_w + 1, row_y - 2, cw - ln_w - 1, 32, 0xE4F0FF);
            gui_draw_line_h(cx + ln_w + 1, row_y + 30, cw - ln_w - 1, 0x88BBDD);
        }
        
        /* Satır numarası */
        char ln_str[4];
        int_to_str(actual_row + 1, ln_str);
        gui_draw_string(ln_str, cx + 4, row_y, 0x99AABB);
        
        /* Metin */
        for (int c = 0; c < NP_MAX_COLS && (cx + ln_w + 8 + c * 16) < cx + cw - 8; c++) {
            if (np_buffer[actual_row][c]) {
                gui_draw_char(np_buffer[actual_row][c], cx + ln_w + 8 + c * 16, row_y, 0x112233);
            }
        }
        
        /* İmleç (Aero Mavi) */
        if (actual_row == np_cursor_row) {
            uint32_t cur_x = cx + ln_w + 8 + np_cursor_col * 16;
            if ((timer_get_ticks() / 50) % 2 == 0) {
                gui_draw_rect(cur_x, row_y - 1, 2, 30, 0x0066CC);
            }
        }
    }
    
    /* Scrollbar (Gümüş Aero) */
    if (np_total_rows > visible_rows) {
        uint32_t sb_x = cx + cw - 8;
        uint32_t sb_h = ch - 34;
        gui_draw_rect(sb_x, text_y, 6, sb_h, 0xDDE8F0);
        int thumb_h = sb_h * visible_rows / np_total_rows;
        if (thumb_h < 20) thumb_h = 20;
        int thumb_y = text_y + (sb_h - thumb_h) * np_scroll_offset / (np_total_rows - visible_rows + 1);
        gui_draw_rounded_rect(sb_x, thumb_y, 6, thumb_h, 3, 0x88AACC);
    }
}
