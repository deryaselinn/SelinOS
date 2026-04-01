# SelinOS — İşletim Sistemi Tasarımı Proje Raporu

---

## 1. Kapak Sayfası

- **Üniversite ve Bölüm Adı:** *(Lütfen doldurunuz)*
- **Dersin Adı ve Kodu:** *(Lütfen doldurunuz)*
- **Proje Başlığı:** Grafik Arayüzlü, Çok Pencereli Bir İşletim Sistemi Çekirdeği Tasarımı — "SelinOS"
- **Hazırlayan:** Selin *(Soyadı ve Öğrenci No doldurunuz)*
- **Tarih:** Nisan 2026

---

## 2. Özet (Abstract)

Bu proje, x86 (i386) mimarisi üzerinde sıfırdan geliştirilmiş, monolitik çekirdek yapısına sahip, grafiksel kullanıcı arayüzü (GUI) sunan bir işletim sistemi çekirdeğidir. **SelinOS v3.5**, Multiboot standardına uygun GRUB önyükleyicisi ile başlatılmakta, 32-bit Korumalı Mod'da çalışmakta ve VESA Framebuffer üzerinden 1920×1080 çözünürlükte 32-bit TrueColor grafik desteği sunmaktadır.

Sistem, **C dili** ile yazılmış bir çekirdek ve **x86 Assembly** ile yazılmış düşük seviyeli donanım arayüzlerinden oluşmaktadır. Pencere Yöneticisi (Window Manager) ile eş zamanlı 8 bağımsız pencerenin yönetildiği, PS/2 Fare ve Klavye sürücüleri, Virtual File System (VFS), PIT Timer, CMOS RTC ve PC Speaker gibi donanım bileşenlerinin kontrol edildiği kapsamlı bir işletim sistemi gerçeklenmiştir.

Geliştirme ortamı olarak **GCC (i686-elf cross-compiler)**, **NASM Assembler**, **GRUB** ISO üreticisi ve **Docker** konteyner tabanlı çapraz derleme zincirleri kullanılmıştır. Test ve doğrulama süreçleri **QEMU** emülatöründe gerçekleştirilmiştir.

---

## 3. Giriş

### 3.1. Projenin Amacı

Bu proje, modern bir işletim sistemi çekirdeğinin düşük seviyeler (Assembly boot, GDT/IDT kurulumu, donanım kesmeleri) ile yüksek seviye bileşenler (GUI motoru, Pencere Yöneticisi, Dosya Sistemi, Kullanıcı Uygulamaları) arasındaki mimarisini anlamak ve uygulamak amacıyla geliştirilmiştir. Hedef, Windows Vista Aero görsel tasarım diliyle donatılmış, kullanıcı dostu bir masaüstü ortamı oluşturmaktır.

### 3.2. Kapsam

SelinOS aşağıdaki özelliklere sahiptir:

- **32-bit Korumalı Mod** (Protected Mode) işlemci modu
- **VESA Framebuffer** tabanlı 1920×1080 @ 32bpp grafik arayüz
- **Double Buffering** ile flicker-free (titremesiz) ekran çizimi
- **Çok pencereli masaüstü** ortamı (eş zamanlı 8 pencere, z-ordering, sürükleme, minimize/maximize)
- **7 yerleşik uygulama** (Terminal, Not Defteri, Hesap Makinesi, Dosya Yöneticisi, Sistem Monitörü, Boyama, Snake Oyunu)
- **Sanal Dosya Sistemi** (VFS) — RAM tabanlı, hiyerarşik dizin yapısı
- **PS/2 Fare ve Klavye sürücüleri** — tam fare tıklama, sürükleme, hız artırma desteği
- **PIT Timer** (100 Hz), **CMOS RTC** donanım saati, **PC Speaker** ses üretimi
- **Boot Splash ekranı** ve açılış melodisi

### 3.3. Kullanılan Teknolojiler

| Bileşen | Teknoloji |
|---|---|
| Çekirdek Dili | C (Freestanding, `-ffreestanding -nostdlib`) |
| Düşük Seviye | x86 Assembly (GAS söz dizimi — `.s` dosyaları) |
| Derleyici | GCC (i686-elf cross-compiler) |
| Assembler | NASM + GAS (GNU Assembler) |
| Önyükleyici | GRUB 2 (Multiboot Standardı) |
| ISO Üretimi | `xorriso` + `grub-mkrescue` |
| Derleme Ortamı | Docker (Debian Bookworm-slim tabanlı konteyner) |
| Emülatör / Test | QEMU (`qemu-system-i386`) |
| Hedef Mimari | i386 (x86, 32-bit) |

---

## 4. Sistem Mimarisi (System Architecture)

### 4.1. Çekirdek (Kernel) Yapısı — Monolitik Çekirdek

SelinOS, **monolitik çekirdek** mimarisini benimsemektedir. Tüm donanım sürücüleri (klavye, fare, zamanlayıcı, hoparlör), dosya sistemi, GUI motoru ve pencere yöneticisi tek bir adres alanında, çekirdek modunda çalışmaktadır. Kullanıcı/çekirdek modu ayrımı bulunmamaktadır; tüm kod Ring 0 ayrıcalık düzeyinde işlenmektedir.

```
┌─────────────────────────────────────────────────────────────┐
│                    KULLANICI UYGULAMALARI                     │
│  Terminal │ Notepad │ Calc │ Dosyalar │ Monitor │ Paint │Snake│
├─────────────────────────────────────────────────────────────┤
│                    PENCERE YÖNETİCİSİ (wm.c)                │
│         Z-Ordering │ Sürükleme │ Minimize │ Maximize         │
├─────────────────────────────────────────────────────────────┤
│                      GUI MOTORU (gui.c)                       │
│    Framebuffer │ Double Buffer │ Font Render │ Gradient        │
├──────────────┬──────────────┬──────────────┬────────────────┤
│ Klavye (IRQ1)│ Fare (IRQ12) │ Timer (IRQ0) │ Speaker (PIT2) │
├──────────────┴──────────────┴──────────────┴────────────────┤
│                 Kesme Yönetimi (IDT + PIC 8259)              │
├─────────────────────────────────────────────────────────────┤
│              Bellek Segmentasyonu (GDT - Flat Model)         │
├─────────────────────────────────────────────────────────────┤
│            Multiboot Bootloader (GRUB 2 + boot.s)            │
└─────────────────────────────────────────────────────────────┘
```

### 4.2. Önyükleme (Bootloading) Süreci

Sistem aşağıdaki adımlarla başlatılır:

1. **BIOS/UEFI → GRUB 2:** Bilgisayar açılırken BIOS, ISO'daki GRUB önyükleyicisini başlatır.
2. **Multiboot Doğrulama:** GRUB, `boot.s` dosyasındaki Multiboot başlığını okur (Magic: `0x1BADB002`). Başlıkta `VIDEOMODE` bayrağı ile **1920×1080 @ 32bpp** Linear Framebuffer istenir.
3. **Protected Mode Girişi:** GRUB, CPU'yu 32-bit Korumalı Mod'a geçirir ve `_start` sembolüne atlar.
4. **Yığın (Stack) Kurulumu:** `boot.s` dosyası 64 KiB'lık BSS yığın alanı ayırır ve `ESP` yazmacına `stack_top` adresini yükler.
5. **C Çekirdeğine Geçiş:** `EAX` (magic) ve `EBX` (multiboot_info*) registerları parametre olarak `kernel_main()` fonksiyonuna aktarılır.

```asm
; boot.s — Kritik Bölüm
mov $stack_top, %esp    ; Stack pointer ayarla
push %ebx               ; Multiboot yapısını C'ye gönder
push %eax               ; Magic Number'ı gönder
call kernel_main         ; C koduna atla
```

6. **Çekirdek Başlatma Sırası (`kernel_main`):**
   - `gdt_install()` → Bellek segmentasyonunu kur
   - `idt_install()` → Kesme tablolarını ve PIC'i yapılandır
   - `timer_install()` → PIT zamanlayıcıyı 100 Hz'e programla
   - `mouse_install()` → PS/2 fareyi kur
   - `sti` → Kesmeleri etkinleştir
   - `gui_init(mbd)` → Framebuffer'ı multiboot bilgisinden al, ekranı başlat
   - Boot Splash (~2 sn) → Masaüstü && Ana render döngüsü

### 4.3. Bellek Yönetimi (Memory Management)

SelinOS, **Flat Memory Model** (düz bellek modeli) kullanmaktadır. GDT (Global Descriptor Table) kurulumunda tüm adres alanı (0 — 4 GB) tek bir kod ve tek bir veri segmenti olarak tanımlanmıştır:

| Segment # | Tür | Base | Limit | Erişim |
|---|---|---|---|---|
| 0 | NULL | 0 | 0 | — |
| 1 | Kernel Code | 0 | 0xFFFFFFFF (4 GB) | 0x9A (Execute/Read) |
| 2 | Kernel Data | 0 | 0xFFFFFFFF (4 GB) | 0x92 (Read/Write) |

**Dinamik bellek tahsisi** için (malloc olmadığından) VFS modülünde sabit boyutlu bir **bellek havuzu (memory pool)** sistemi kullanılmaktadır:

```c
#define MAX_NODES 100
struct vfs_node memory_pool[MAX_NODES];
int pool_index = 0;
```

Yeni bir dosya/klasör oluşturulduğunda `pool_index` artırılarak havuzdan düğüm tahsis edilir. Sayfalama (paging) mekanizması uygulanmamıştır.

---

## 5. Temel Bileşenler ve Tasarım Kararları

### 5.1. Kesme Yönetimi (Interrupt Handling)

SelinOS, **256 girişli IDT** (Interrupt Descriptor Table) ile donanım ve yazılım kesmelerini yönetir. Intel 8259 PIC (Programmable Interrupt Controller) çifti yeniden haritalanarak IRQ hatları Int 32-47'ye kaydırılmıştır:

| IRQ | Interrupt # | Aygıt | İşleyici |
|---|---|---|---|
| IRQ0 | Int 32 | PIT Timer | `timer_handler()` — ticks sayacı |
| IRQ1 | Int 33 | PS/2 Klavye | `keyboard_handler()` — scancode → ASCII + dispatch |
| IRQ12 | Int 44 | PS/2 Fare | `mouse_handler()` — 3-byte paket çözümlemesi |

**PIC Maskeleri:**
- Master PIC (0x21): `0xF8` — Sadece IRQ0, IRQ1, IRQ2 (cascade) açık
- Slave PIC (0xA1): `0xEF` — Sadece IRQ12 açık

### 5.2. Zamanlayıcı (PIT Timer)

Intel 8254 PIT, Channel 0 üzerinden **100 Hz** (10 ms periyot) frekansında programlanmıştır:

```c
uint16_t divisor = 1193182 / 100;  // = 11931
outb(0x43, 0x36);                  // Channel 0, Mode 3 (Square Wave)
outb(0x40, divisor & 0xFF);        // LSB
outb(0x40, (divisor >> 8) & 0xFF); // MSB
```

Timer verileri oyun döngüsü hız kontrolü, uptime hesaplama, imleç yanıp sönme efekti ve boot splash zamanlama amacıyla kullanılmaktadır.

### 5.3. Klavye Sürücüsü

PS/2 klavye sürücüsü aşağıdaki yeteneklere sahiptir:
- **Scancode → ASCII** dönüşümü (Normal + Shifted haritalar)
- **Modifier tuşları:** Shift, CapsLock, Ctrl
- **Özel tuşlar:** Ok tuşları (Extended 0xE0 prefix), ESC, Delete, Home, End
- **Ctrl+S:** Notepad uygulamasında dosya kaydetme kısayolu
- **Uygulama bazlı tuş yönlendirme:** Aktif pencereye göre `dispatch_key()` ile uygun uygulamaya iletilir

### 5.4. Fare Sürücüsü

PS/2 fare sürücüsü (IRQ12) tam paket senkronizasyonlu çalışmaktadır:
- **3-byte PS/2 Protokolü:** Byte 0 (durum + işaret bitleri), Byte 1 (X delta), Byte 2 (Y delta)
- **Paket senkronizasyonu:** Byte 0'ın Bit 3'ü kontrol edilerek kayma hatası tespit edilir
- **9-bit sign extension:** İşaretli hareket değerleri byte 0'daki sign bitlerinden türetilir
- **Hız artırma (acceleration):** 5 pikselden hızlı hareketlerde ×1.5 çarpan uygulanır
- **Sol/Sağ/Orta buton:** Pencere sürükleme, uygulamalar arası tıklama, sağ tık menüsü

### 5.5. Dosya Sistemi (VFS — Virtual File System)

SelinOS, **RAM tabanlı sanal dosya sistemi** kullanmaktadır. Hiyerarşik ağaç yapısında düğümler (node) kullanılarak dosya ve klasörler yönetilir:

```c
struct vfs_node {
    char name[32];
    int is_dir;
    struct vfs_node* parent;
    struct vfs_node* children[16]; // MAX_CHILDREN
    int child_count;
    char data[256];                // Dosya içeriği
    int data_len;
};
```

**Desteklenen Komutlar:**

| Komut | İşlev |
|---|---|
| `ls` | Dizin içeriğini listele |
| `mkdir <isim>` | Yeni klasör oluştur |
| `touch <isim>` | Boş dosya oluştur |
| `cd <klasör>` | Dizin değiştir (.. ve / destekli) |
| `cat <dosya>` | Dosya içeriğini oku |
| `write <dosya> <içerik>` | Dosyaya veri yaz (otomatik oluşturma) |
| `rm <isim>` | Dosya veya klasör sil |
| `pwd` | Mevcut dizin yolunu göster |

### 5.6. Grafiksel Kullanıcı Arayüzü (GUI Motoru)

GUI motoru, Multiboot'tan alınan **VESA Linear Framebuffer** üzerinde 32-bit (RGBA) piksel bazlı çizim yapar. **Double Buffering** ile görüntü flicker'ı ortadan kaldırılmıştır:

```c
static uint32_t backbuffer[1920 * 1080]; // Arka tampon
// Tüm çizimler backbuffer'a yapılır
// Her frame'de memcpy ile framebuffer'a aktarılır
```

**Çizim Primitifleri:**
- `gui_draw_pixel()` — Tek piksel
- `gui_draw_rect()` — Dikdörtgen
- `gui_draw_rounded_rect()` — Köşeleri yuvarlatılmış dikdörtgen
- `gui_draw_gradient()` — Dikey renk geçişi
- `gui_draw_circle()` — Daire (Bresenham algoritması)
- `gui_draw_line_h()` — Yatay çizgi
- `gui_draw_char() / gui_draw_string()` — 8×16 piksel font ile metin
- `gui_draw_char_styled() / gui_draw_string_styled()` — Dinamik çoklu font (Regular, Terminal, Bold, Italic)
- `gui_blend()` — Alfa karışımı (renk blending)

**Dinamik Font Sistemi:**

Dört farklı font stili desteklenmektedir:

| Stil | Ölçek | Özellik | Kullanıldığı Yer |
|---|---|---|---|
| REGULAR (0) | 2× | Standart font | Genel metinler |
| TERMINAL (1) | 1× | İnce, pikselli | Terminal penceresi |
| BOLD (2) | 2× + gölge | Kalın, gölgeli | Dosya Yöneticisi, Skor kartları |
| ITALIC (3) | 2× + eğik | Eğik, sanatsal | Paint araçları |

### 5.7. Pencere Yöneticisi (Window Manager)

SelinOS, eş zamanlı **maksimum 8 pencere** yönetebilen yığın tabanlı bir Pencere Yöneticisi (WM) içerir:

- **Z-ordering:** Pencereler çizim sırasıyla yönetilir; tıklanan pencere öne getirilir
- **Sürükleme:** Başlık çubuğundan tutarak fare ile pencere konumlandırma
- **Minimize/Maximize/Kapat** butonları
- **Uygulama entegrasyonu:** Her pencere bir `app_type` ile ilişkilendirilir ve render/input uygun uygulamaya yönlendirilir
- **Aero Glass** görsel tema: yarı saydam cam efektli başlık çubukları, gradient arkaplanlar

### 5.8. Donanım Saati (CMOS RTC)

Anakart üzerindeki CMOS çipinden **saat, dakika, saniye, gün, ay, yıl** bilgileri okunmaktadır. BCD formatından decimal'e dönüşüm yapılır. UIP (Update In Progress) kontrolü ile güvenli okuma sağlanır. Türkiye saat dilimi (UTC+3) düzeltmesi uygulanmaktadır.

### 5.9. PC Speaker

Intel 8254 PIT'in Channel 2'si kullanılarak frekans bazlı ses üretimi yapılmaktadır. Sistem açılışında iki tonlu (A5: 880 Hz, E6: 1320 Hz) boot melodisi çalınır.

---

## 6. Uygulama ve Kod Yapısı

### 6.1. Klasör Yapısı

```
SelinOS/
├── src/
│   ├── boot.s            # Multiboot bootloader (Assembly)
│   ├── sys.s             # ISR wrappers (Assembly)
│   ├── kernel.c          # Ana çekirdek — başlatma ve render döngüsü
│   ├── gdt.c / gdt.h     # Global Descriptor Table
│   ├── idt.c / idt.h     # Interrupt Descriptor Table + PIC
│   ├── timer.c / timer.h # PIT Timer sürücüsü (100 Hz)
│   ├── keyboard.c / .h   # PS/2 Klavye sürücüsü
│   ├── mouse.c / mouse.h # PS/2 Fare sürücüsü
│   ├── cmos.c / cmos.h   # CMOS RTC donanım saati  
│   ├── speaker.c / .h    # PC Speaker ses sürücüsü
│   ├── gui.c / gui.h     # GUI motoru (framebuffer, çizim, masaüstü)
│   ├── wm.c / wm.h       # Pencere Yöneticisi
│   ├── shell.c / shell.h # Komut satırı kabuğu
│   ├── vfs.c / vfs.h     # Virtual File System
│   ├── string.c / .h     # String kütüphanesi (strlen, strcmp, strcpy...)
│   ├── font.h            # 8×8 piksel font verisi
│   ├── font_pro.h        # 8×16 piksel gelişmiş font verisi
│   ├── io.h              # Port I/O (inb/outb) fonksiyonları
│   ├── multiboot.h       # Multiboot yapı tanımları
│   │
│   │ -- Uygulamalar --
│   ├── notepad.c / .h    # Not Defteri (çok satırlı editör)
│   ├── calc.c / calc.h   # Hesap Makinesi (tıklanabilir GUI)
│   ├── filemgr.c / .h    # Dosya Yöneticisi (Explorer tarzı)
│   ├── paint.c / paint.h # Boyama uygulaması
│   ├── sysmon.c / .h     # Sistem Monitörü
│   └── game.c / game.h   # Snake oyunu
│
├── Dockerfile            # Docker derleme ortamı
├── build.sh              # Linux/Docker derleme betiği
├── build.bat             # Windows derleme betiği (Docker çağrısı)
├── run.bat               # QEMU ile test betiği
├── linker.ld             # Linker scripti
└── grub.cfg              # GRUB yapılandırması
```

### 6.2. Kritik Kod Parçaları

#### 6.2.1. GDT Kurulumu (Flat Memory Model)

```c
// gdt.c — Tüm belleğe erişim sağlayan segment kurulumu
gdt_set_gate(0, 0, 0, 0, 0);                  // NULL segment
gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);   // Kernel Code (4 GB)
gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);   // Kernel Data (4 GB)
gdt_flush();  // Assembly ile CPU'ya yüklenir
```

#### 6.2.2. Kesme Kurulumu ve PIC Yeniden Haritalama

```c
// idt.c — PIC remapping (IRQ 0-15 → Int 32-47)
outb(0x20, 0x11); outb(0xA0, 0x11);  // ICW1: Başlat
outb(0x21, 0x20); outb(0xA1, 0x28);  // ICW2: Offset ayarla
outb(0x21, 0x04); outb(0xA1, 0x02);  // ICW3: Cascade
outb(0x21, 0x01); outb(0xA1, 0x01);  // ICW4: 8086 modu

// ISR bağlama
idt_set_gate(32, (uint32_t)irq0_timer, 0x08, 0x8E);
idt_set_gate(33, (uint32_t)irq1_kb,    0x08, 0x8E);
idt_set_gate(44, (uint32_t)irq12_mouse,0x08, 0x8E);
```

#### 6.2.3. PS/2 Fare Paket Çözümleme (9-bit Sign Extension)

```c
// mouse.c — Donanımdan gelen 3-byte paket
int dx = (int)mouse_byte[1];
int dy = (int)mouse_byte[2];

if (mouse_byte[0] & 0x10) dx = dx - 256;  // X sign bit
if (mouse_byte[0] & 0x20) dy = dy - 256;  // Y sign bit

// Hız artırma (acceleration)
if (abs_dx > 5) dx = dx * 3 / 2;
if (abs_dy > 5) dy = dy * 3 / 2;
```

#### 6.2.4. Pencere Yöneticisi — Uygulama Dispatch

```c
// keyboard.c — Aktif pencereye göre tuş yönlendirme
switch (w->app_type) {
    case APP_TERMINAL:  shell_handle_special(ch, special); break;
    case APP_NOTEPAD:   notepad_handle_key(ch, special);   break;
    case APP_CALCULATOR:calc_handle_key(ch);               break;
    case APP_SNAKE:     game_handle_special(ch, special);  break;
}
```

---

## 7. Test ve Analiz

### 7.1. Test Senaryoları

| # | Senaryo | Sonuç |
|---|---|---|
| 1 | GRUB ile ISO boot, splash ekranı görüntüleme | ✅ Başarılı |
| 2 | Masaüstü ikonlarına tıklayarak uygulama açma (7 uygulama) | ✅ Başarılı |
| 3 | Eş zamanlı 8 pencere açıp sürükleme ve z-ordering testi | ✅ Başarılı |
| 4 | Terminate/minimize/maximize buton işlevselliği | ✅ Başarılı |
| 5 | Shell'de VFS komutları (ls, mkdir, cd, cat, write, rm, pwd) | ✅ Başarılı |
| 6 | Notepad'de dosya açma, düzenleme, Ctrl+S ile kaydetme | ✅ Başarılı |
| 7 | Hesap makinesinde tıklanabilir butonlarla hesaplama | ✅ Başarılı |
| 8 | Paint'te fare ile tuval üzerine çizim, renk ve fırça boyutu değişimi | ✅ Başarılı |
| 9 | Snake oyununda WASD kontrol, skor takibi, Game Over/Restart | ✅ Başarılı |
| 10 | Sistem saati (CMOS RTC) ve uptime doğrulaması | ✅ Başarılı |
| 11 | Boot sesi (PC Speaker melodi) çalma testi | ✅ Başarılı |

### 7.2. Performans Gözlemleri

- **Framebuffer boyutu:** 1920 × 1080 × 4 byte = ~8 MB/frame. Double buffering ile toplam ~16 MB statik bellek ayrılmıştır.
- **Derleme süresi:** Docker konteyner ile ISO oluşturma ~20 saniye.
- **Render döngüsü:** Sonsuz döngüde sürekli masaüstü render edilir. QEMU altında akıcı fare hareketi ve pencere sürüklemesi elde edilmiştir.
- **VFS Kapasitesi:** Maksimum 100 düğüm (dosya + klasör) hafıza havuzunda yönetilir.

### 7.3. Ekran Görüntüleri

*(Bu bölüme QEMU'dan alınan ekran görüntüleri eklenmelidir: masaüstü, uygulama pencereleri, terminal komutları, Snake oyunu vb.)*

---

## 8. Karşılaşılan Zorluklar ve Çözümler

### 8.1. PS/2 Fare Paket Senkronizasyonu
**Sorun:** Fare sürücüsü ilk kurulumda paketlerin kaymasına (byte misalignment) neden oluyordu; imleç rastgele zıplıyordu.
**Çözüm:** Byte 0'ın Bit 3'ünün PS/2 protokolünde daima 1 olması gerektiği kuralına göre senkronizasyon kontrolü eklendi. Eşleşmeyen baytlar atılarak doğru paket sınırı tespit edildi.

### 8.2. Framebuffer Double Buffering Bellek Boyutu
**Sorun:** 1920×1080 çözünürlükte iki adet tam ekran tampon için ~16 MB statik bellek gerekmekteydi. Freestanding C ortamında bu alan BSS segmentinden tahsis edildi.
**Çözüm:** Yığın boyutu 64 KiB'a çıkarıldı ve tampon dizileri global static olarak tanımlanarak linker tarafından otomatik yerleştirildi.

### 8.3. PIC IRQ Çakışmaları
**Sorun:** BIOS varsayılan PIC haritalamada IRQ 0-7, CPU exception'ları (Int 0-31) ile çakışıyordu.
**Çözüm:** PIC yeniden haritalama (remapping) ile IRQ hatları Int 32-47 aralığına kaydırıldı.

### 8.4. Docker Tabanlı Cross-Compilation
**Sorun:** Windows ana makinede i686-elf GCC zinciri doğrudan bulunmamaktadır.
**Çözüm:** Debian tabanlı Docker imajı oluşturularak `gcc-multilib`, `nasm`, `grub-pc-bin`, `xorriso` ve `mtools` paketleri yüklenmiştir. `build.bat` betiği ile tek komutla derleme otomatize edilmiştir.

---

## 9. Sonuç

SelinOS projesi, bir işletim sistemi çekirdeğinin sıfırdan inşa edilmesinde karşılaşılan tüm temel mühendislik problemlerini (bellek yönetimi, donanım sürücüleri, kesme mekanizması, grafik çizim, pencere yönetimi) pratik olarak çözme fırsatı sunmuştur.

Projenin en önemli kazanımları:
- **Düşük seviye donanım programlama** deneyimi (x86 Assembly, GDT/IDT, PIC, PIT, CMOS, PS/2)
- **Freestanding C ortamında** standart kütüphane olmadan yazılım geliştirme becerisi
- **GUI motoru tasarımı:** Piksel bazlı çizim primitiflerinden yığılmış pencere yöneticisine uzanan tam bir grafik altyapı
- **Windows Vista Aero** tasarım dilinin yeniden üretilmesi

### Gelecekte Eklenebilecek Özellikler

- **Sayfalama (Paging)** ile sayfa bazlı bellek yönetimi
- **Kullanıcı Modu (Ring 3)** ve System Call mekanizması
- **FAT12/FAT16** disk tabanlı gerçek dosya sistemi
- **Ağ (Network) sürücüsü** ve TCP/IP protokol desteği
- **Çoklu görev (Multitasking)** ile süreç zamanlama ve context switching

---

## 10. Kaynakça

1. **OSDev Wiki** — *osdev.org* — Bootloader, GDT, IDT, PIC, PIT, PS/2 Fare/Klavye, VESA VBE
2. **Intel® 64 and IA-32 Architectures Software Developer's Manual** — Segment yapıları, Protected Mode
3. **Tanenbaum, A.S. (2015).** *Modern Operating Systems, 4th Edition* — Monolitik çekirdek mimarisi, kesme yönetimi
4. **Silberschatz, A., Galvin, P.B., Gagne, G. (2018).** *Operating System Concepts, 10th Edition* — Dosya sistemleri, bellek yönetimi
5. **GRUB 2 Manual** — *gnu.org/software/grub* — Multiboot specification
6. **James Molloy's Kernel Tutorial** — *jamesmolloy.co.uk* — GDT/IDT/ISR implementasyonu

---

*Bu rapor SelinOS v3.5 (PRO Aurora Edition) kaynak kodlarına dayanılarak hazırlanmıştır. Toplam ~45 kaynak dosyası, ~2500+ satır C ve Assembly kodu içermektedir.*
