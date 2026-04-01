#ifndef PAINT_APP_H
#define PAINT_APP_H

#include "wm.h"

/* SelinOS Boyama - Fare ile piksel çizim uygulaması */
#define CANVAS_W 200
#define CANVAS_H 150

void paint_init(void);
void paint_handle_mouse(struct Window* w, int mx, int my, int btn);
void paint_render(struct Window* w);

#endif
