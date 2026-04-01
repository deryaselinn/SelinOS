#ifndef GAME_H
#define GAME_H

#include <stdint.h>

/* 
 * SelinOS Oyun Motoru (Snake Game Engine)
 * Rapor: İşletim sistemi üzerinde çalışan ilk oyun uygulaması.
 * Klavye girdisiyle (WASD) yönetilen, GUI üzerine render edilen Snake oyunu.
 */

/* Oyun Durumu Sabitleri */
#define GAME_NONE    0
#define GAME_SNAKE   1

/* Snake Grid Boyutları */
#define SNAKE_COLS   20
#define SNAKE_ROWS   14
#define CELL_SIZE    22
#define SNAKE_MAX    (SNAKE_COLS * SNAKE_ROWS)

/* Yön Sabitleri */
#define DIR_UP    0
#define DIR_RIGHT 1
#define DIR_DOWN  2
#define DIR_LEFT  3

/* Oyun API */
void game_init_snake(void);
void game_handle_key(char c);
void game_handle_special(char c, int special);
void game_tick(void);           /* Otomatik ilerleme (frame-based) */
void game_render(uint32_t wx, uint32_t wy, uint32_t ww, uint32_t wh);
int  game_is_active(void);
void game_exit(void);

#endif
