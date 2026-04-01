#include "game.h"
#include "string.h"
#include "cmos.h"

/* GUI çizim fonksiyonlarına erişim */
extern void gui_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
extern void gui_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t fg);
extern void gui_draw_string_styled(const char* str, uint32_t x, uint32_t y, uint32_t fg, int style);
extern void gui_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color);
extern void gui_draw_gradient(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c1, uint32_t c2);
extern void gui_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
extern void gui_draw_line_h(uint32_t x, uint32_t y, uint32_t w, uint32_t color);

#define FONT_STYLE_BOLD    2
#define FONT_STYLE_ITALIC  3

/* ====================== OYUN DURUMU ====================== */
static int game_active = GAME_NONE;

/* Snake Verileri */
static int snake_x[SNAKE_MAX];
static int snake_y[SNAKE_MAX];
static int snake_len = 0;
static int snake_dir = DIR_RIGHT;
static int food_x = 0, food_y = 0;
static int score = 0;
static int game_over = 0;
static int high_score = 0;

/* Basit Rastgele Sayi Üreteci (Linear Congruential Generator) */
static uint32_t rng_state = 42;

static uint32_t game_random(void) {
    rng_state = rng_state * 1103515245 + 12345;
    return (rng_state >> 16) & 0x7FFF;
}

/* Verilen koordinatın yılanın gövdesinde olup olmadığını kontrol et */
static int is_snake_body(int x, int y) {
    for (int i = 0; i < snake_len; i++) {
        if (snake_x[i] == x && snake_y[i] == y) return 1;
    }
    return 0;
}

/* Yiyecegi rastgele bir konuma yerlestir (ylanin uzerinde olmayan) */
static void place_food(void) {
    int attempts = 0;
    do {
        food_x = game_random() % SNAKE_COLS;
        food_y = game_random() % SNAKE_ROWS;
        attempts++;
    } while (is_snake_body(food_x, food_y) && attempts < 200);
}

/* ====================== API ====================== */

int game_is_active(void) {
    return game_active != GAME_NONE;
}

void game_exit(void) {
    game_active = GAME_NONE;
}

/* Snake oyununu baslatir */
void game_init_snake(void) {
    game_active = GAME_SNAKE;
    game_over = 0;
    score = 0;
    snake_dir = DIR_RIGHT;
    snake_len = 4;
    
    /* CMOS saatinden rastgele tohum al */
    struct rtc_time now;
    cmos_read_rtc(&now);
    rng_state = now.second * 3571 + now.minute * 131 + now.hour * 17;
    
    /* Yilani ortaya yerlestir */
    for (int i = 0; i < snake_len; i++) {
        snake_x[i] = SNAKE_COLS / 2 - i;
        snake_y[i] = SNAKE_ROWS / 2;
    }
    
    place_food();
}

/* Oyun mantigi: Bir adim ilerle */
void game_tick(void) {
    if (game_active != GAME_SNAKE || game_over) return;
    
    /* Yeni kafa pozisyonunu hesapla */
    int new_x = snake_x[0];
    int new_y = snake_y[0];
    
    switch (snake_dir) {
        case DIR_UP:    new_y--; break;
        case DIR_DOWN:  new_y++; break;
        case DIR_LEFT:  new_x--; break;
        case DIR_RIGHT: new_x++; break;
    }
    
    /* Duvar carpisma kontrolu */
    if (new_x < 0 || new_x >= SNAKE_COLS || new_y < 0 || new_y >= SNAKE_ROWS) {
        game_over = 1;
        if (score > high_score) high_score = score;
        return;
    }
    
    /* Kendine carpisma kontrolu */
    for (int i = 0; i < snake_len; i++) {
        if (snake_x[i] == new_x && snake_y[i] == new_y) {
            game_over = 1;
            if (score > high_score) high_score = score;
            return;
        }
    }
    
    /* Yiyecek yeme kontrolu */
    int ate_food = (new_x == food_x && new_y == food_y);
    
    /* Govdeyi kaydir (kuyruktan basla, zincir etkisi) */
    if (!ate_food) {
        for (int i = snake_len - 1; i > 0; i--) {
            snake_x[i] = snake_x[i-1];
            snake_y[i] = snake_y[i-1];
        }
    } else {
        /* Büyu: Mevcut govdeyi kaydir ve uzunlugu artir */
        if (snake_len < SNAKE_MAX - 1) {
            for (int i = snake_len; i > 0; i--) {
                snake_x[i] = snake_x[i-1];
                snake_y[i] = snake_y[i-1];
            }
            snake_len++;
        }
        score += 10;
        place_food();
    }
    
    /* Yeni kafayi yerlestir */
    snake_x[0] = new_x;
    snake_y[0] = new_y;
}

/* Klavye girdisini isle (WASD + Q) */
void game_handle_special(char c, int special) {
    if (game_over) {
        if (c == 'r' || c == 'R') game_init_snake();
        if (c == 'q' || c == 'Q') game_exit();
        return;
    }
    
    /* UP: 1, DOWN: 2, LEFT: 3, RIGHT: 4 */
    if (special == 1 || c == 'w' || c == 'W') { if (snake_dir != DIR_DOWN) snake_dir = DIR_UP; }
    else if (special == 2 || c == 's' || c == 'S') { if (snake_dir != DIR_UP)   snake_dir = DIR_DOWN; }
    else if (special == 3 || c == 'a' || c == 'A') { if (snake_dir != DIR_RIGHT) snake_dir = DIR_LEFT; }
    else if (special == 4 || c == 'd' || c == 'D') { if (snake_dir != DIR_LEFT)  snake_dir = DIR_RIGHT; }
    else if (c == 'q' || c == 'Q') game_exit();
}

void game_handle_key(char c) {
    game_handle_special(c, 0);
}

/* Snake oyununu pencere icerisine ciz — Aero Neon Blue Edition */
void game_render(uint32_t wx, uint32_t wy, uint32_t ww, uint32_t wh) {
    (void)ww; (void)wh;
    
    uint32_t gx = wx + 25;                     /* Grid baslangic X */
    uint32_t gy = wy + 50;                     /* Grid baslangic Y */
    uint32_t panel_x = gx + SNAKE_COLS * CELL_SIZE + 20;  /* Sag panel X */
    
    /* --- OYUN ALANI ARKAPLAN (Aydınlık Beyaz/Mavi dama tahtası) --- */
    for (int r = 0; r < SNAKE_ROWS; r++) {
        for (int c = 0; c < SNAKE_COLS; c++) {
            uint32_t color = ((r + c) % 2 == 0) ? 0xE8F0FA : 0xDDE8F4;
            gui_draw_rect(gx + c * CELL_SIZE, gy + r * CELL_SIZE, CELL_SIZE - 1, CELL_SIZE - 1, color);
        }
    }
    
    /* Grid çerçevesi */
    gui_draw_rect(gx - 1, gy - 1, SNAKE_COLS * CELL_SIZE + 2, 1, 0x88AACC);
    gui_draw_rect(gx - 1, gy + SNAKE_ROWS * CELL_SIZE, SNAKE_COLS * CELL_SIZE + 2, 1, 0x88AACC);
    gui_draw_rect(gx - 1, gy - 1, 1, SNAKE_ROWS * CELL_SIZE + 2, 0x88AACC);
    gui_draw_rect(gx + SNAKE_COLS * CELL_SIZE, gy - 1, 1, SNAKE_ROWS * CELL_SIZE + 2, 0x88AACC);
    
    /* --- YİYECEK (Parlak altın yıldız) --- */
    uint32_t fx = gx + food_x * CELL_SIZE + CELL_SIZE / 2;
    uint32_t fy = gy + food_y * CELL_SIZE + CELL_SIZE / 2;
    gui_draw_circle(fx, fy, CELL_SIZE / 2 - 2, 0xFFAA00);
    gui_draw_circle(fx - 1, fy - 1, 3, 0xFFDD55); /* Parlama efekti */
    
    /* --- YILAN GÖVDESİ (Elektrik Mavisi Neon) --- */
    for (int i = snake_len - 1; i >= 0; i--) {
        uint32_t sx = gx + snake_x[i] * CELL_SIZE + 1;
        uint32_t sy = gy + snake_y[i] * CELL_SIZE + 1;
        
        /* Renk: Bastan (parlak mavi) kuyruga (koyu lacivert) gradient */
        uint8_t intensity = 255 - (i * 160 / (snake_len > 1 ? snake_len : 1));
        if (intensity < 80) intensity = 80;
        
        if (i == 0) {
            /* Kafa: Parlak Elektrik Mavisi */
            gui_draw_rect(sx, sy, CELL_SIZE - 2, CELL_SIZE - 2, 0x0088FF);
            gui_draw_rect(sx + 1, sy + 1, CELL_SIZE - 4, 4, 0x55BBFF); /* cam yansıma */
            /* Gozler */
            if (snake_dir == DIR_RIGHT || snake_dir == DIR_LEFT) {
                gui_draw_rect(sx + (snake_dir == DIR_RIGHT ? CELL_SIZE - 7 : 3), sy + 4, 3, 3, 0xFFFFFF);
                gui_draw_rect(sx + (snake_dir == DIR_RIGHT ? CELL_SIZE - 7 : 3), sy + CELL_SIZE - 9, 3, 3, 0xFFFFFF);
            } else {
                gui_draw_rect(sx + 4, sy + (snake_dir == DIR_DOWN ? CELL_SIZE - 7 : 3), 3, 3, 0xFFFFFF);
                gui_draw_rect(sx + CELL_SIZE - 9, sy + (snake_dir == DIR_DOWN ? CELL_SIZE - 7 : 3), 3, 3, 0xFFFFFF);
            }
        } else {
            /* Govde: Gradient Mavi parcalar + cam efekti */
            uint32_t body_color = ((uint32_t)0 << 16) | ((uint32_t)(intensity / 2) << 8) | ((uint32_t)intensity);
            gui_draw_rect(sx + 1, sy + 1, CELL_SIZE - 4, CELL_SIZE - 4, body_color);
            gui_draw_rect(sx + 2, sy + 2, CELL_SIZE - 6, 3, 0x55AAEE); /* mini cam yansıma */
        }
    }
    
    /* --- BİLGİ PANELİ (Aero Glass Sidebar) --- */
    gui_draw_gradient(panel_x, gy, 250, SNAKE_ROWS * CELL_SIZE, 0xEEF4FA, 0xDDE8F2);
    gui_draw_rect(panel_x, gy, 1, SNAKE_ROWS * CELL_SIZE, 0x88AACC);
    
    /* Skor Kartı */
    gui_draw_rounded_rect(panel_x + 10, gy + 10, 230, 60, 5, 0xDDEEF8);
    gui_draw_gradient(panel_x + 11, gy + 11, 228, 30, 0xFFFFFF, 0xEEF4FA);
    gui_draw_string_styled("SKOR", panel_x + 20, gy + 14, 0x004488, FONT_STYLE_BOLD);
    char score_str[12];
    int_to_str(score, score_str);
    gui_draw_string_styled(score_str, panel_x + 20, gy + 40, 0x112233, FONT_STYLE_ITALIC);
    
    /* En Yüksek Skor Kartı */
    gui_draw_rounded_rect(panel_x + 10, gy + 80, 230, 60, 5, 0xDDEEF8);
    gui_draw_gradient(panel_x + 11, gy + 81, 228, 30, 0xFFFFFF, 0xEEF4FA);
    gui_draw_string_styled("EN YUKSEK", panel_x + 20, gy + 84, 0xCC6600, FONT_STYLE_BOLD);
    char hi_str[12];
    int_to_str(high_score, hi_str);
    gui_draw_string_styled(hi_str, panel_x + 20, gy + 110, 0x112233, FONT_STYLE_ITALIC);
    
    /* Uzunluk Kartı */
    gui_draw_rounded_rect(panel_x + 10, gy + 150, 230, 60, 5, 0xDDEEF8);
    gui_draw_gradient(panel_x + 11, gy + 151, 228, 30, 0xFFFFFF, 0xEEF4FA);
    gui_draw_string_styled("UZUNLUK", panel_x + 20, gy + 154, 0x006644, FONT_STYLE_BOLD);
    char len_str[12];
    int_to_str(snake_len, len_str);
    gui_draw_string_styled(len_str, panel_x + 20, gy + 180, 0x112233, FONT_STYLE_ITALIC);
    
    /* Kontrol bilgisi */
    gui_draw_string("WASD:Hareket", panel_x + 15, gy + 230, 0x667788);
    gui_draw_string("Q: Cikis", panel_x + 15, gy + 258, 0x667788);
    
    /* --- GAME OVER EKRANI (Vista hata kutusu stili) --- */
    if (game_over) {
        uint32_t ox = gx + 15;
        uint32_t oy = gy + SNAKE_ROWS * CELL_SIZE / 2 - 55;
        int box_w = SNAKE_COLS * CELL_SIZE - 30;
        
        /* Gölge */
        gui_draw_rounded_rect(ox + 3, oy + 3, box_w, 110, 6, 0x667788);
        /* Dış çerçeve */
        gui_draw_rounded_rect(ox, oy, box_w, 110, 6, 0xBBCCDD);
        /* İç cam */
        gui_draw_gradient(ox + 1, oy + 1, box_w - 2, 55, 0xFFFFFF, 0xEEF4FA);
        gui_draw_gradient(ox + 1, oy + 55, box_w - 2, 54, 0xE8F0F8, 0xDDE8F0);
        /* Kırmızı başlık */
        gui_draw_rounded_rect(ox + 8, oy + 8, box_w - 16, 30, 4, 0xDD4444);
        gui_draw_gradient(ox + 9, oy + 9, box_w - 18, 15, 0xFF8888, 0xDD4444);
        gui_draw_string_styled("OYUN BITTI!", ox + 30, oy + 11, 0xFFFFFF, FONT_STYLE_BOLD);
        
        gui_draw_string("Skor:", ox + 20, oy + 50, 0x334455);
        gui_draw_string_styled(score_str, ox + 110, oy + 50, 0x004488, FONT_STYLE_BOLD);
        gui_draw_string("R:Tekrar  Q:Cikis", ox + 20, oy + 80, 0x667788);
    }
}

