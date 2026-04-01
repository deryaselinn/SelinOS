#include "keyboard.h"
#include "io.h"
#include "wm.h"

/* ============================================================
 *  SelinOS KLAVYE SÜRÜCÜSÜ v3.0
 *  Yenilikler: Ok tuşları, ESC, Ctrl, Delete, Home/End
 *  WM entegrasyonu: Aktif pencereye göre tuş yönlendirme
 * ============================================================ */

/* Shell ve uygulama fonksiyonları */
extern void shell_handle_char(char c);
extern void shell_handle_special(char c, int special);
extern void notepad_handle_key(char c, int special_key);
extern void calc_handle_key(char c);
extern void game_handle_key(char c);
void game_handle_special(char c, int special);
extern int  game_is_active(void);

/* Modifier durum takibi */
int shift_pressed = 0;
int capslock_on = 0;
int ctrl_pressed = 0;

/* Extended key prefix flag */
static int extended_key = 0;

/* Normal Klavye Haritası */
static unsigned char keymap_normal[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8',     /* 0-9  */
  '9', '0', '-', '=', '\b',
  '\t',
  'q', 'w', 'e', 'r',
  't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,
  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',
 '\'', '`',   0,
 '\\', 'z', 'x', 'c', 'v', 'b', 'n',
  'm', ',', '.', '/',   0,
  '*',
    0,
  ' ',
    0,
};

/* Shift Klavye Haritası */
static unsigned char keymap_shifted[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*',
  '(', ')', '_', '+', '\b',
  '\t',
  'Q', 'W', 'E', 'R',
  'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0,
  'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':',
  '"', '~',   0,
  '|', 'Z', 'X', 'C', 'V', 'B', 'N',
  'M', '<', '>', '?',   0,
  '*',
    0,
  ' ',
    0,
};

/* Aktif pencereye tuş yönlendir */
static void dispatch_key(char ch, int special) {
    int active = wm_get_active();
    if (active < 0) {
        /* Pencere yoksa shell'e gönder */
        if (special || ch) shell_handle_special(ch, special);
        return;
    }
    
    struct Window* w = wm_get_window(active);
    if (!w) return;
    
    switch (w->app_type) {
        case APP_TERMINAL:
            shell_handle_special(ch, special);
            break;
        case APP_NOTEPAD:
            notepad_handle_key(ch, special);
            break;
        case APP_CALCULATOR:
            if (!special && ch) calc_handle_key(ch);
            break;
        case APP_SNAKE:
            game_handle_special(ch, special);
            break;
        default:
            /* Diğer uygulamalar: sadece normal tuşları shell'e yollama */
            break;
    }
}

/* ISR - Klavye kesmesi işleyicisi */
void keyboard_handler(void) {
    uint8_t scancode = inb(0x60);
    
    /* Extended key prefix (0xE0): Bir sonraki byte özel tuştur */
    if (scancode == 0xE0) {
        extended_key = 1;
        return;
    }
    
    /* Extended key işleme (ok tuşları, Delete, Home, End...) */
    if (extended_key) {
        extended_key = 0;
        
        /* Bırakma sinyallerini atla */
        if (scancode & 0x80) return;
        
        int special = 0;
        switch (scancode) {
            case 72: special = 1; break;  /* UP */
            case 80: special = 2; break;  /* DOWN */
            case 75: special = 3; break;  /* LEFT */
            case 77: special = 4; break;  /* RIGHT */
            case 83: special = 5; break;  /* DELETE */
            case 71: special = 6; break;  /* HOME */
            case 79: special = 7; break;  /* END */
        }
        
        if (special) {
            dispatch_key(0, special);
        }
        return;
    }
    
    /* --- MODİFİER TUŞ DURUMLARI --- */
    
    /* Left/Right Shift basıldı */
    if (scancode == 42 || scancode == 54) {
        shift_pressed = 1;
        return;
    }
    /* Shift bırakıldı */
    if (scancode == 170 || scancode == 182) {
        shift_pressed = 0;
        return;
    }
    
    /* Left Ctrl basıldı (scancode 29) */
    if (scancode == 29) {
        ctrl_pressed = 1;
        return;
    }
    /* Ctrl bırakıldı (29 + 0x80 = 157) */
    if (scancode == 157) {
        ctrl_pressed = 0;
        return;
    }
    
    /* CapsLock toggle */
    if (scancode == 58) {
        capslock_on = !capslock_on;
        return;
    }
    
    /* ESC tuşu (scancode 1) */
    if (scancode == 1) {
        /* Aktif pencereyi kapat */
        int active = wm_get_active();
        if (active >= 0) {
            struct Window* w = wm_get_window(active);
            if (w && w->app_type == APP_SNAKE) {
                game_handle_key('q');  /* Snake'den çık */
            }
        }
        return;
    }
    
    /* Tuş bırakma sinyallerini atla */
    if (scancode & 0x80) return;
    
    /* Scancode'u ASCII'ye çevir */
    if (scancode >= 128) return;
    
    char ch;
    if (shift_pressed) {
        ch = keymap_shifted[scancode];
    } else {
        ch = keymap_normal[scancode];
    }
    
    /* CapsLock harf etkisi */
    if (capslock_on) {
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        else if (ch >= 'A' && ch <= 'Z') ch += 32;
    }
    
    /* Ctrl kombinasyonları */
    if (ctrl_pressed && ch) {
        if (ch == 's' || ch == 'S') {
            /* Ctrl+S: Notepad kaydet */
            int active = wm_get_active();
            if (active >= 0) {
                struct Window* w = wm_get_window(active);
                if (w && w->app_type == APP_NOTEPAD) {
                    extern void notepad_save(void);
                    notepad_save();
                }
            }
            return;
        }
        return;  /* Diğer ctrl kombinasyonlarını yut */
    }
    
    /* Geçerli karakter ise aktif uygulamaya yönlendir */
    if (ch != 0) {
        dispatch_key(ch, 0);
    }
}
