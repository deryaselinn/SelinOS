#include "vfs.h"
#include "string.h"

/* Ekran Sürücüsünde komut islerken yazi basabilmek icin */
extern void terminal_writestring(const char* data);

/* C dilinde (Kernel seviyesinde) malloc (dinamik bellek) olmadıgı icin hafiza havuzu */
#define MAX_NODES 100
struct vfs_node memory_pool[MAX_NODES];
int pool_index = 0;

/* Global degiskenler: Kok dozu ve Su an icinde bulundugumuz klasor */
struct vfs_node root;
struct vfs_node* current_dir;

/* İsletim sistemine yeni bir eleman uretip donduren (Memory Allocation simülasyonu) Core fonksiyon */
static struct vfs_node* create_node(const char* name, int is_dir, struct vfs_node* parent) {
    if (pool_index >= MAX_NODES) return 0;

    struct vfs_node* new_node = &memory_pool[pool_index++];
    
    strcpy(new_node->name, name);
    new_node->is_dir = is_dir;
    new_node->parent = parent;
    new_node->child_count = 0;
    new_node->data_len = 0;
    new_node->data[0] = '\0';
    
    return new_node;
}

/* Çekirdek açılır açılmaz "root" isimli ana klasoru sisteme yerlestirir. */
void vfs_init() {
    strcpy(root.name, "root");
    root.is_dir = 1;
    root.parent = &root; 
    root.child_count = 0;
    root.data_len = 0;
    
    current_dir = &root;

    /* Masaüstünde görünecek başlangıç klasörlerini yarat */
    vfs_mkdir("Belgeler");
    vfs_mkdir("Resimler");
    vfs_mkdir("Sistem");
    
    /* Ornek bir dosya olustur */
    struct vfs_node* hosg = create_node("hosgeldin.txt", 0, &root);
    if (hosg) {
        strcpy(hosg->data, "Hos geldiniz! SelinOS v3.5 PRO Aurora Edition");
        hosg->data_len = strlen(hosg->data);
        root.children[root.child_count++] = hosg;
    }
}

/* KOMUT 1: LS (Bulunulan klasordeki dosyalari listele) */
void vfs_ls() {
    if (current_dir->child_count == 0) {
        terminal_writestring("  (Bos Klasor...)\n");
        return;
    }

    for (int i = 0; i < current_dir->child_count; i++) {
        struct vfs_node* child = current_dir->children[i];
        if (child->is_dir) {
            terminal_writestring("  [KLASOR]  ");
        } else {
            terminal_writestring("  [DOSYA ]  ");
        }
        terminal_writestring(child->name);
        terminal_writestring("\n");
    }
}

/* KOMUT 2: MKDIR */
void vfs_mkdir(const char* name) {
    if (current_dir->child_count >= MAX_CHILDREN) {
        terminal_writestring("  [-] Klasor limiti doldu.\n");
        return;
    }
    struct vfs_node* n = create_node(name, 1, current_dir);
    if (n) {
        current_dir->children[current_dir->child_count++] = n;
        terminal_writestring("  [+] Klasor olusturuldu: ");
        terminal_writestring(name);
        terminal_writestring("\n");
    } else {
        terminal_writestring("  [-] Sistem Hafizasi Dolu!\n");
    }
}

/* KOMUT 3: TOUCH */
void vfs_touch(const char* name) {
    if (current_dir->child_count >= MAX_CHILDREN) {
        terminal_writestring("  [-] Dosya limiti doldu.\n");
        return;
    }
    struct vfs_node* n = create_node(name, 0, current_dir);
    if (n) {
        current_dir->children[current_dir->child_count++] = n;
        terminal_writestring("  [+] Dosya olusturuldu: ");
        terminal_writestring(name);
        terminal_writestring("\n");
    }
}

/* KOMUT 4: CD */
void vfs_cd(const char* name) {
    if (strcmp(name, "..") == 0) {
        current_dir = current_dir->parent;
        return;
    }
    if (strcmp(name, "/") == 0 || strcmp(name, "~") == 0) {
        current_dir = &root;
        return;
    }
    for (int i = 0; i < current_dir->child_count; i++) {
        struct vfs_node* child = current_dir->children[i];
        if (child->is_dir && strcmp(child->name, name) == 0) {
            current_dir = child;
            return;
        }
    }
    terminal_writestring("  [-] Klasor bulunamadi: ");
    terminal_writestring(name);
    terminal_writestring("\n");
}

/* KOMUT 5: CAT (Dosya icerigini oku) */
void vfs_cat(const char* name) {
    for (int i = 0; i < current_dir->child_count; i++) {
        struct vfs_node* child = current_dir->children[i];
        if (!child->is_dir && strcmp(child->name, name) == 0) {
            if (child->data_len > 0) {
                terminal_writestring("  ");
                terminal_writestring(child->data);
                terminal_writestring("\n");
            } else {
                terminal_writestring("  (Bos dosya)\n");
            }
            return;
        }
    }
    terminal_writestring("  [-] Dosya bulunamadi: ");
    terminal_writestring(name);
    terminal_writestring("\n");
}

/* KOMUT 6: WRITE (Dosyaya veri yaz) */
void vfs_write(const char* name, const char* content) {
    for (int i = 0; i < current_dir->child_count; i++) {
        struct vfs_node* child = current_dir->children[i];
        if (!child->is_dir && strcmp(child->name, name) == 0) {
            strcpy(child->data, content);
            child->data_len = strlen(content);
            terminal_writestring("  [+] Dosyaya yazildi.\n");
            return;
        }
    }
    /* Dosya yoksa otomatik olustur ve yaz */
    if (current_dir->child_count < MAX_CHILDREN) {
        struct vfs_node* n = create_node(name, 0, current_dir);
        if (n) {
            strcpy(n->data, content);
            n->data_len = strlen(content);
            current_dir->children[current_dir->child_count++] = n;
            terminal_writestring("  [+] Dosya olusturuldu ve yazildi.\n");
        }
    } else {
        terminal_writestring("  [-] Dosya limiti doldu.\n");
    }
}

/* KOMUT 7: RM (Dosya veya klasor sil) */
void vfs_rm(const char* name) {
    for (int i = 0; i < current_dir->child_count; i++) {
        struct vfs_node* child = current_dir->children[i];
        if (strcmp(child->name, name) == 0) {
            /* Diziyi sola kaydir (silinen elemanin yerini kapat) */
            for (int j = i; j < current_dir->child_count - 1; j++) {
                current_dir->children[j] = current_dir->children[j+1];
            }
            current_dir->child_count--;
            terminal_writestring("  [+] Silindi: ");
            terminal_writestring(name);
            terminal_writestring("\n");
            return;
        }
    }
    terminal_writestring("  [-] Bulunamadi: ");
    terminal_writestring(name);
    terminal_writestring("\n");
}

/* KOMUT 8: PWD (Mevcut dizin yolunu goster) */
void vfs_pwd() {
    /* Tersine yol olustur (current -> root) */
    struct vfs_node* path[16];
    int depth = 0;
    struct vfs_node* n = current_dir;
    
    while (n != n->parent && depth < 16) {
        path[depth++] = n;
        n = n->parent;
    }
    path[depth++] = &root;
    
    terminal_writestring("  /");
    for (int i = depth - 1; i >= 0; i--) {
        terminal_writestring(path[i]->name);
        if (i > 0) terminal_writestring("/");
    }
    terminal_writestring("\n");
}
