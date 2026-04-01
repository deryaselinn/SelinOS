#include "calc.h"
#include "string.h"

extern void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
extern void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
extern void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c1, uint32_t c2);
extern void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style);
extern void gui_draw_char(char c, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);

#define FONT_STYLE_BOLD    2
#define FONT_STYLE_ITALIC  3

/* ============================================================
 *  SelinOS HESAP MAKİNESİ v4.0
 *  Vista Aero Edition: Cam ekran, açık butonlar.
 * ============================================================ */

static int calc_display_val = 0;    /* Ekrandaki sayı */
static int calc_stored_val = 0;     /* İşlem öncesi saklanan sayı */
static char calc_operator = 0;     /* Aktif operatör (+,-,*,/) */
static int calc_new_input = 1;     /* Yeni sayı girişi başladı mı */
static int calc_error = 0;        /* Hata durumu (sıfıra bölme) */

void calc_init(void) {
    calc_display_val = 0;
    calc_stored_val = 0;
    calc_operator = 0;
    calc_new_input = 1;
    calc_error = 0;
}

static void calc_do_operation(void) {
    if (calc_operator == '+') calc_stored_val += calc_display_val;
    else if (calc_operator == '-') calc_stored_val -= calc_display_val;
    else if (calc_operator == '*') calc_stored_val *= calc_display_val;
    else if (calc_operator == '/') {
        if (calc_display_val == 0) { calc_error = 1; return; }
        calc_stored_val /= calc_display_val;
    }
    else calc_stored_val = calc_display_val;
    
    calc_display_val = calc_stored_val;
}

static void calc_press_digit(int digit) {
    if (calc_error) { calc_init(); }
    if (calc_new_input) {
        calc_display_val = digit;
        calc_new_input = 0;
    } else {
        if (calc_display_val < 99999999 && calc_display_val > -99999999)
            calc_display_val = calc_display_val * 10 + digit;
    }
}

static void calc_press_operator(char op) {
    if (calc_error) { calc_init(); }
    if (!calc_new_input && calc_operator) {
        calc_do_operation();
    } else {
        calc_stored_val = calc_display_val;
    }
    calc_operator = op;
    calc_new_input = 1;
}

static void calc_press_equals(void) {
    if (calc_error) { calc_init(); return; }
    if (calc_operator) {
        calc_do_operation();
        calc_operator = 0;
    }
    calc_new_input = 1;
}

static void calc_press_clear(void) {
    calc_init();
}

static void calc_press_sign(void) {
    calc_display_val = -calc_display_val;
}

void calc_handle_key(char c) {
    if (c >= '0' && c <= '9') calc_press_digit(c - '0');
    else if (c == '+') calc_press_operator('+');
    else if (c == '-') calc_press_operator('-');
    else if (c == '*') calc_press_operator('*');
    else if (c == '/') calc_press_operator('/');
    else if (c == '\n' || c == '=') calc_press_equals();
    else if (c == 'c' || c == 'C') calc_press_clear();
}

/* Buton düzeni tanımları */
static const char* btn_labels[5][4] = {
    {"C",  "+/-", "%",  "/"},
    {"7",  "8",   "9",  "*"},
    {"4",  "5",   "6",  "-"},
    {"1",  "2",   "3",  "+"},
    {"0",  ".",   "=",  " "},
};

static const uint32_t btn_colors[5][4] = {
    {0xAABBCC, 0xAABBCC, 0xAABBCC, 0xDD8844},  /* C, +/-, %, / -> Gümüş + Turuncu */
    {0xDDE8F0, 0xDDE8F0, 0xDDE8F0, 0xDD8844},  /* 7,8,9,* -> Açık Gri + Turuncu */
    {0xDDE8F0, 0xDDE8F0, 0xDDE8F0, 0xDD8844},  /* 4,5,6,- */
    {0xDDE8F0, 0xDDE8F0, 0xDDE8F0, 0xDD8844},  /* 1,2,3,+ */
    {0xDDE8F0, 0xDDE8F0, 0x44AA77, 0xDDE8F0},  /* 0, ., = (Yeşil), boş */
};

void calc_handle_click(struct Window* w, int mx, int my) {
    /* Butonlar pencere içinde */
    int pad = 12;
    int btn_w = (w->w - pad * 2 - 3 * 8) / 4;
    int btn_h = 48;
    int start_x = w->x + pad;
    int start_y = w->y + 140;
    
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 4; col++) {
            int bx = start_x + col * (btn_w + 8);
            int by = start_y + row * (btn_h + 8);
            
            if (mx >= bx && mx < bx + btn_w && my >= by && my < by + btn_h) {
                const char* label = btn_labels[row][col];
                if (label[0] >= '0' && label[0] <= '9') calc_press_digit(label[0] - '0');
                else if (label[0] == '+' && label[1] == '/') calc_press_sign();
                else if (label[0] == 'C') calc_press_clear();
                else if (label[0] == '+') calc_press_operator('+');
                else if (label[0] == '-') calc_press_operator('-');
                else if (label[0] == '*') calc_press_operator('*');
                else if (label[0] == '/') calc_press_operator('/');
                else if (label[0] == '=') calc_press_equals();
                return;
            }
        }
    }
}

void calc_render(struct Window* w) {
    uint32_t cx = w->x + 12;
    uint32_t cy = w->y + 48;
    uint32_t cw = w->w - 24;
    
    /* Pencere arkaplanı — Aydınlık Aero */
    gui_draw_gradient(w->x + 2, w->y + 36, w->w - 4, w->h - 38, 0xEEF4FA, 0xDDE8F2);
    
    /* Ekran (display) arkaplanı — Aero Cam Görünüm */
    gui_draw_rounded_rect(cx, cy, cw, 70, 8, 0xAABBCC);
    gui_draw_gradient(cx + 2, cy + 2, cw - 4, 34, 0xFFFFFF, 0xEEF4FA);
    gui_draw_gradient(cx + 2, cy + 36, cw - 4, 32, 0xE8F0F8, 0xDDE8F0);
    
    /* Operatör göstergesi */
    if (calc_operator) {
        char op_str[2] = {calc_operator, 0};
        gui_draw_string(op_str, cx + 10, cy + 10, 0x667788);
    }
    
    /* Sayı gösterimi */
    char display[16];
    if (calc_error) {
        strcpy(display, "Hata!");
    } else {
        int_to_str(calc_display_val, display);
    }
    
    /* Sayıyı sağa hizala */
    int dlen = strlen(display);
    uint32_t dx = cx + cw - 20 - dlen * 18;
    gui_draw_string_styled(display, dx, cy + 22, calc_error ? 0xDD4444 : 0x112233, FONT_STYLE_BOLD);
    
    /* Butonlar (Aero Glass) */
    int pad = 12;
    int btn_w = (w->w - pad * 2 - 3 * 8) / 4;
    int btn_h = 48;
    int start_x = w->x + pad;
    int start_y = w->y + 140;
    
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 4; col++) {
            int bx = start_x + col * (btn_w + 8);
            int by = start_y + row * (btn_h + 8);
            
            uint32_t bg = btn_colors[row][col];
            /* Gölge */
            gui_draw_rounded_rect(bx + 1, by + 1, btn_w, btn_h, 6, 0xBBCCDD);
            /* Buton gövdesi */
            gui_draw_rounded_rect(bx, by, btn_w, btn_h, 6, bg);
            /* Cam yansıma (üst yarı parlak) */
            uint32_t highlight = (bg == 0xDD8844) ? 0xFFBB88 : (bg == 0x44AA77) ? 0x88DDAA : 0xFFFFFF;
            gui_draw_gradient(bx + 2, by + 2, btn_w - 4, btn_h / 2 - 2, highlight, bg);
            
            /* Buton etiketi (BOLD) */
            const char* label = btn_labels[row][col];
            int llen = strlen(label);
            uint32_t lx = bx + (btn_w - llen * 18) / 2;
            uint32_t ly = by + (btn_h - 28) / 2;
            uint32_t fg = (bg == 0xDD8844 || bg == 0x44AA77) ? 0xFFFFFF : 0x223344;
            gui_draw_string_styled(label, lx, ly, fg, FONT_STYLE_BOLD);
        }
    }
}
