#ifndef SHELL_H
#define SHELL_H

/* SelinOS Kabuk (Shell) Arayüzü v2.0
 * Komut çözümleme, VFS entegrasyonu, oyun başlatıcı ve sistem bilgisi.
 */
void shell_init(void);
void shell_handle_char(char c);

#endif
