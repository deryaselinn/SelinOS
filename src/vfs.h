#ifndef VFS_H
#define VFS_H

/* RAM Uzerinde Sanal Dosya Sistemi (VFS) Limitleri */
#define MAX_CHILDREN 15
#define MAX_NAME 32
#define MAX_DATA 256

/* Her bir klasor veya dosyanin bilgisayardaki donanimsal karsiligi (Node / Dugum) */
struct vfs_node {
    char name[MAX_NAME];                        /* Dosya veya klasor ismi */
    int is_dir;                                 /* Eğer 1 ise klasordur, degilse dosyadir */
    char data[MAX_DATA];                        /* Dosya icerigi (text) */
    int data_len;                               /* Dosya icerik uzunlugu */
    struct vfs_node* parent;                    /* Bir Ust klasoru (Geri cikmak icin) */
    struct vfs_node* children[MAX_CHILDREN];    /* İcine acilan dosyalari tutan Array */
    int child_count;                            /* Icindeki dosya sayisi */
};

/* Terminale sunulacak olan Isletim Sistemi Sistem Cagrilari Fonksiyonlari (API) */
void vfs_init(void);
void vfs_ls(void);
void vfs_mkdir(const char* name);
void vfs_touch(const char* name);
void vfs_cd(const char* name);
void vfs_cat(const char* name);
void vfs_write(const char* name, const char* content);
void vfs_rm(const char* name);
void vfs_pwd(void);

#endif
