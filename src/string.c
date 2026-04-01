#include "string.h"
#include <stdint.h>

/* Freestanding SelinOS Strings C Code */

size_t strlen(const char* str) {
    size_t len = 0;
    while(str[len]) len++;
    return len;
}

int strcmp(const char* s1, const char* s2) {
    while(*s1 && (*s1 == *s2)) {
        s1++; 
        s2++;
    }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

int strncmp(const char* s1, const char* s2, size_t n) {
    while(n && *s1 && (*s1 == *s2)) {
        s1++; 
        s2++; 
        n--;
    }
    if (n == 0) return 0;
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

char* strcpy(char* dest, const char* src) {
    char* orig = dest;
    while((*dest++ = *src++));
    return orig;
}

char* strcat(char* dest, const char* src) {
    char* ptr = dest + strlen(dest);
    while (*src != '\0') {
        *ptr++ = *src++;
    }
    *ptr = '\0';
    return dest;
}

void* memset(void* dest, int val, size_t len) {
    unsigned char* ptr = dest;
    while(len-- > 0) {
        *ptr++ = val;
    }
    return dest;
}

void* memcpy(void* dest, const void* src, size_t n) {
    uint32_t* d = (uint32_t*)dest;
    const uint32_t* s = (const uint32_t*)src;
    size_t n4 = n / 4;
    size_t rem = n % 4;
    
    while(n4-- > 0) {
        *d++ = *s++;
    }
    
    unsigned char* d_byte = (unsigned char*)d;
    const unsigned char* s_byte = (const unsigned char*)s;
    while(rem-- > 0) {
        *d_byte++ = *s_byte++;
    }
    return dest;
}

/* Tam sayıyı ASCII karakter dizisine dönüştürür (Negatif destekli) */
void int_to_str(int num, char* buf) {
    int i = 0;
    int negative = 0;
    
    if (num == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    
    if (num < 0) {
        negative = 1;
        num = -num;
    }
    
    char tmp[12];
    while (num > 0) {
        tmp[i++] = (num % 10) + '0';
        num /= 10;
    }
    
    int j = 0;
    if (negative) buf[j++] = '-';
    while (i > 0) buf[j++] = tmp[--i];
    buf[j] = '\0';
}
