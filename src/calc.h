#ifndef CALC_H
#define CALC_H

#include "wm.h"

/* SelinOS Hesap Makinesi - Tıklanabilir butonlu tamsayı hesaplayıcı */
void calc_init(void);
void calc_handle_key(char c);
void calc_handle_click(struct Window* w, int mx, int my);
void calc_render(struct Window* w);

#endif
