#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

/* Klavye port sabitleri */
#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

#include "io.h"

/* Özel tuş kodları (0x80+ aralığında, ASCII ile çakışmaz) */
#define KEY_UP      0x80
#define KEY_DOWN    0x81
#define KEY_LEFT    0x82
#define KEY_RIGHT   0x83
#define KEY_ESC     0x84
#define KEY_DELETE  0x85
#define KEY_HOME    0x86
#define KEY_END     0x87
#define KEY_PGUP    0x88
#define KEY_PGDN    0x89
#define KEY_F1      0x8A
#define KEY_F2      0x8B

/* ISR tarafından çağırılan işleyici */
void keyboard_handler(void);

/* Klavye durum bilgileri */
extern int shift_pressed;
extern int capslock_on;
extern int ctrl_pressed;

#endif
