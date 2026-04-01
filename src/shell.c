#include "shell.h"
#include "string.h"
#include "vfs.h"
#include "cmos.h"
#include "game.h"
#include "wm.h"
#include "timer.h"
#include "notepad.h"
#include "calc.h"
#include "filemgr.h"
#include "paint.h"

extern void terminal_putchar(char c);
extern void terminal_writestring(const char* data);
extern void terminal_initialize(void);
extern void terminal_set_color(uint32_t color);

#define C_SHELL_PROMPT 0xFF6EC7
#define C_SHELL_ERROR  0xFF4488
#define C_SHELL_SUCCESS 0xBD5FFF
#define C_SHELL_TEXT    0xF5E8FF

/* ============================================================
 *  SelinOS KABUK (SHELL) v3.5
 *  Aurora Edition: WM entegrasyonu ve neon tasarim.
 * ============================================================ */

/* Komut Tamponu ve Geçmişi */
#define CMD_BUFFER_SIZE 256
#define HIST_SIZE 8
static char cmd_buffer[CMD_BUFFER_SIZE];
static int cmd_index = 0;

static char cmd_history[HIST_SIZE][CMD_BUFFER_SIZE];
static int hist_count = 0;
static int hist_current = -1;

/* Shell başlatıcı */
void shell_init(void) {
    vfs_init();
    terminal_set_color(C_SHELL_SUCCESS);
    terminal_writestring(" SelinOS Shell v3.5 (PRO)\n");
    terminal_set_color(C_SHELL_TEXT);
    terminal_writestring(" 'help' yazin.\n\n");
    terminal_set_color(C_SHELL_PROMPT);
    terminal_writestring(" root> ");
    terminal_set_color(C_SHELL_TEXT);
}

/* Komut çözümleme ve çalıştırma motoru */
static void shell_execute(void) {
    cmd_buffer[cmd_index] = '\0';
    if (cmd_index == 0) return;
    
    /* Geçmişe ekle */
    if (hist_count < HIST_SIZE) {
        strcpy(cmd_history[hist_count++], cmd_buffer);
    } else {
        for (int h = 0; h < HIST_SIZE-1; h++) strcpy(cmd_history[h], cmd_history[h+1]);
        strcpy(cmd_history[HIST_SIZE-1], cmd_buffer);
    }
    hist_current = -1;
    
    char kmt[32];
    char arg[64];
    char arg2[128];
    int i = 0, j = 0;
    
    /* 1. Kelime: Komut */
    while (cmd_buffer[i] != ' ' && cmd_buffer[i] != '\0' && i < 31) {
        kmt[i] = cmd_buffer[i]; i++;
    }
    kmt[i] = '\0';
    while (cmd_buffer[i] == ' ') i++;
    
    /* 2. Kelime: Argüman */
    j = 0;
    while (cmd_buffer[i] != ' ' && cmd_buffer[i] != '\0' && j < 63) {
        arg[j] = cmd_buffer[i]; i++; j++;
    }
    arg[j] = '\0';
    while (cmd_buffer[i] == ' ') i++;
    
    /* 3. Kalan: İkinci argüman */
    j = 0;
    while (cmd_buffer[i] != '\0' && j < 127) {
        arg2[j] = cmd_buffer[i]; i++; j++;
    }
    arg2[j] = '\0';
    
    /* =========================== KOMUT İŞLEYİCİ =========================== */
    
    if (strcmp(kmt, "ls") == 0) {
        vfs_ls();
    }
    else if (strcmp(kmt, "mkdir") == 0) {
        if (arg[0] == '\0') {
            terminal_set_color(C_SHELL_ERROR);
            terminal_writestring("  Kullanim: mkdir <isim>\n");
        }
        else vfs_mkdir(arg);
    }
    else if (strcmp(kmt, "touch") == 0) {
        if (arg[0] == '\0') terminal_writestring("  Kullanim: touch <isim>\n");
        else vfs_touch(arg);
    }
    else if (strcmp(kmt, "cd") == 0) {
        if (arg[0] == '\0') terminal_writestring("  Kullanim: cd <klasor>\n");
        else vfs_cd(arg);
    }
    else if (strcmp(kmt, "cat") == 0) {
        if (arg[0] == '\0') terminal_writestring("  Kullanim: cat <dosya>\n");
        else vfs_cat(arg);
    }
    else if (strcmp(kmt, "write") == 0) {
        if (arg[0] == '\0' || arg2[0] == '\0')
            terminal_writestring("  Kullanim: write <dosya> <icerik>\n");
        else
            vfs_write(arg, arg2);
    }
    else if (strcmp(kmt, "rm") == 0) {
        if (arg[0] == '\0') terminal_writestring("  Kullanim: rm <isim>\n");
        else vfs_rm(arg);
    }
    else if (strcmp(kmt, "pwd") == 0) {
        vfs_pwd();
    }
    else if (strcmp(kmt, "echo") == 0) {
        terminal_writestring("  ");
        terminal_writestring(arg);
        if (arg2[0] != '\0') {
            terminal_writestring(" ");
            terminal_writestring(arg2);
        }
        terminal_writestring("\n");
    }
    else if (strcmp(kmt, "clear") == 0) {
        terminal_initialize();
        terminal_set_color(C_SHELL_SUCCESS);
        terminal_writestring(" SelinOS Shell v3.5 (PRO)\n");
        terminal_set_color(C_SHELL_PROMPT);
        terminal_writestring("\n root> ");
        terminal_set_color(C_SHELL_TEXT);
        return;
    }
    else if (strcmp(kmt, "help") == 0) {
        terminal_set_color(C_SHELL_SUCCESS);
        terminal_writestring("  === SelinOS v3.5 (PRO) ===\n");
        terminal_set_color(C_SHELL_TEXT);
        terminal_writestring("  -- Dosya Sistemi --\n");
        terminal_writestring("  ls      Dosya listele\n");
        terminal_writestring("  mkdir   Klasor olustur\n");
        terminal_writestring("  touch   Dosya olustur\n");
        terminal_writestring("  cd      Klasor degistir\n");
        terminal_writestring("  cat     Dosya oku\n");
        terminal_writestring("  write   Dosyaya yaz\n");
        terminal_writestring("  rm      Sil\n");
        terminal_writestring("  pwd     Dizin yolu\n");
        terminal_writestring("  -- Uygulamalar --\n");
        terminal_writestring("  notepad Not Defteri\n");
        terminal_writestring("  calc    Hesap Makinesi\n");
        terminal_writestring("  files   Dosya Yoneticisi\n");
        terminal_writestring("  paint   Boyama\n");
        terminal_writestring("  sysmon  Sistem Monitoru\n");
        terminal_writestring("  snake   Yilan Oyunu\n");
        terminal_writestring("  -- Sistem --\n");
        terminal_writestring("  uname   Sistem bilgisi\n");
        terminal_writestring("  date    Tarih ve saat\n");
        terminal_writestring("  uptime  Calisma suresi\n");
        terminal_writestring("  neofetch Sistem ozeti\n");
        terminal_writestring("  clear   Ekrani temizle\n");
        terminal_writestring("  shutdown Sistemi Kapat\n");
    }
    else if (strcmp(kmt, "uname") == 0) {
        terminal_writestring("  SelinOS v3.5 i386 (Aurora)\n");
        terminal_writestring("  Kernel: SelinOS Kernel C\n");
        terminal_writestring("  Boot: Aurora Boot (v2.0)\n");
    }
    else if (strcmp(kmt, "date") == 0) {
        struct rtc_time now;
        cmos_read_rtc(&now);
        
        char buf[32];
        char num[8];
        buf[0] = '\0';
        strcat(buf, "  ");
        
        int_to_str(now.day, num);
        if (now.day < 10) strcat(buf, "0");
        strcat(buf, num); strcat(buf, "/");
        
        int_to_str(now.month, num);
        if (now.month < 10) strcat(buf, "0");
        strcat(buf, num); strcat(buf, "/");
        
        int_to_str(now.year, num);
        strcat(buf, num); strcat(buf, " ");
        
        int_to_str(now.hour, num);
        if (now.hour < 10) strcat(buf, "0");
        strcat(buf, num); strcat(buf, ":");
        
        int_to_str(now.minute, num);
        if (now.minute < 10) strcat(buf, "0");
        strcat(buf, num); strcat(buf, ":");
        
        int_to_str(now.second, num);
        if (now.second < 10) strcat(buf, "0");
        strcat(buf, num);
        
        terminal_writestring(buf);
        terminal_writestring("\n");
    }
    else if (strcmp(kmt, "uptime") == 0) {
        uint32_t secs = timer_get_seconds();
        char buf[32]; char num[12];
        buf[0] = '\0';
        strcat(buf, "  ");
        
        int_to_str(secs / 3600, num); strcat(buf, num); strcat(buf, "s ");
        int_to_str((secs % 3600) / 60, num); strcat(buf, num); strcat(buf, "dk ");
        int_to_str(secs % 60, num); strcat(buf, num); strcat(buf, "sn");
        
        terminal_writestring(buf);
        terminal_writestring("\n");
    }
    else if (strcmp(kmt, "neofetch") == 0) {
        terminal_set_color(C_SHELL_SUCCESS);
        terminal_writestring("   ____        _ _       ___  ____ \n");
        terminal_writestring("  / ___|  ___ | (_)_ __ / _ \\/ ___|\n");
        terminal_writestring("  \\___ \\ / _ \\| | | '_ \\| | |\\___ \\\n");
        terminal_writestring("   ___) |  __/| | | | | | |_| |___) |\n");
        terminal_writestring("  |____/ \\___||_|_|_| |_|\\___/|____/\n");
        terminal_set_color(C_SHELL_PROMPT);
        terminal_writestring("  OS: SelinOS v3.5 (PRO Edition)\n");
        terminal_set_color(C_SHELL_TEXT);
        terminal_writestring("  Kernel: Freestanding C\n");
        terminal_writestring("  Arch: i386 (x86 32-bit)\n");
        terminal_writestring("  Shell: SelinOS Shell v3.5\n");
        terminal_writestring("  GPU: VESA Framebuffer (Accel)\n");
        terminal_writestring("  VFS: RAM Disk (100 node)\n");
    }
    else if (strcmp(kmt, "shutdown") == 0) {
        terminal_set_color(C_SHELL_ERROR);
        terminal_writestring("\n  SelinOS Kapatiliyor...\n");
        for(volatile int i=0; i<10000000; i++); 
        __asm__ __volatile__("cli; hlt");
    }
    /* === YENİ UYGULAMA KOMUTLARI === */
    else if (strcmp(kmt, "notepad") == 0) {
        terminal_writestring("  Not Defteri aciliyor...\n");
        notepad_init();
        if (arg[0] != '\0') {
            notepad_open_file(arg);
            wm_open(APP_NOTEPAD, "Not Defteri");
        } else {
            wm_open(APP_NOTEPAD, "Not Defteri");
        }
    }
    else if (strcmp(kmt, "calc") == 0) {
        terminal_writestring("  Hesap Makinesi aciliyor...\n");
        calc_init();
        wm_open(APP_CALCULATOR, "Hesap Makinesi");
    }
    else if (strcmp(kmt, "files") == 0) {
        terminal_writestring("  Dosya Yoneticisi aciliyor...\n");
        filemgr_init();
        wm_open(APP_FILEMGR, "Dosya Yoneticisi");
    }
    else if (strcmp(kmt, "sysmon") == 0) {
        terminal_writestring("  Sistem Monitoru aciliyor...\n");
        wm_open(APP_SYSMON, "Sistem Monitoru");
    }
    else if (strcmp(kmt, "paint") == 0) {
        terminal_writestring("  Boyama aciliyor...\n");
        paint_init();
        wm_open(APP_PAINT, "Boyama");
    }
    else if (strcmp(kmt, "snake") == 0) {
        terminal_writestring("  Snake oyunu baslatiliyor...\n");
        game_init_snake();
        wm_open(APP_SNAKE, "Snake");
    }
    else {
        terminal_set_color(C_SHELL_ERROR);
        terminal_writestring("  [-] Bilinmeyen: ");
        terminal_writestring(kmt);
        terminal_writestring("\n  'help' yazin.\n");
        terminal_set_color(C_SHELL_TEXT);
    }
}

/* Klavyeden gelen her karakteri işle */
void shell_handle_special(char c, int special) {
    if (special == 1) { /* UP - Geçmişte yukarı */
        if (hist_count > 0) {
            if (hist_current == -1) hist_current = hist_count - 1;
            else if (hist_current > 0) hist_current--;
            
            /* Mevcut komutu temizle */
            while(cmd_index > 0) { terminal_putchar('\b'); cmd_index--; }
            
            /* Geçmiştekini yaz */
            strcpy(cmd_buffer, cmd_history[hist_current]);
            cmd_index = strlen(cmd_buffer);
            terminal_writestring(cmd_buffer);
        }
        return;
    }
    if (special == 2) { /* DOWN - Geçmişte aşağı */
        if (hist_current != -1) {
            if (hist_current < hist_count - 1) hist_current++;
            else hist_current = -1;
            
            while(cmd_index > 0) { terminal_putchar('\b'); cmd_index--; }
            
            if (hist_current != -1) {
                strcpy(cmd_buffer, cmd_history[hist_current]);
                cmd_index = strlen(cmd_buffer);
                terminal_writestring(cmd_buffer);
            } else {
                cmd_buffer[0] = '\0';
                cmd_index = 0;
            }
        }
        return;
    }
    
    if (c == '\n') {
        terminal_putchar('\n');
        shell_execute();
        cmd_index = 0;
        cmd_buffer[0] = '\0';
        terminal_set_color(C_SHELL_PROMPT);
        terminal_writestring(" root> ");
        terminal_set_color(C_SHELL_TEXT);
    }
    else if (c == '\b') {
        if (cmd_index > 0) {
            cmd_index--;
            terminal_putchar('\b');
        }
    }
    else if (c != 0) {
        if (cmd_index < CMD_BUFFER_SIZE - 1) {
            cmd_buffer[cmd_index++] = c;
            terminal_putchar(c);
        }
    }
}

void shell_handle_char(char c) {
    shell_handle_special(c, 0);
}
