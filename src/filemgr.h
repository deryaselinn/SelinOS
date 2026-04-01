#ifndef FILEMGR_H
#define FILEMGR_H

#include "wm.h"

/* SelinOS Dosya Yöneticisi - VFS entegreli dosya gezgini */
void filemgr_init(void);
void filemgr_handle_click(struct Window* w, int mx, int my);
void filemgr_render(struct Window* w);

#endif
