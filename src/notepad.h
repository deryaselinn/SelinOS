#ifndef NOTEPAD_H
#define NOTEPAD_H

#include "wm.h"

/* SelinOS Not Defteri - Çok satırlı metin editörü */
#define NP_MAX_ROWS 24
#define NP_MAX_COLS 60

void notepad_init(void);
void notepad_handle_key(char c, int special_key);
void notepad_render(struct Window* w);
void notepad_open_file(const char* filename);
void notepad_save(void);

#endif
