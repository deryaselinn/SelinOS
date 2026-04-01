#ifndef STRING_H
#define STRING_H

#include <stddef.h>

/* SelinOS Freestanding String Kütüphanesi (stdlib olmadan, kernel seviyesi).
 * Rapor (Faz: Shell & VFS): Kullanıcı komutlarını ayrıştırma ve metin işleme.
 */

size_t strlen(const char* str);
int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
char* strcpy(char* dest, const char* src);
char* strcat(char* dest, const char* src);
void* memset(void* dest, int val, size_t len);
void* memcpy(void* dest, const void* src, size_t n);

/* Sayıyı ASCII metin dizisine dönüştürür (itoa muadili) */
void int_to_str(int num, char* buf);

#endif
