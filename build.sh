#!/bin/bash
set -e

echo "[+] Compilation Started (i386-elf-gcc / nasm via Docker)"
echo "[+] Assembling all .s files..."

# Tüm assembly dosyalarini derler
for file in src/*.s; do
    gcc -m32 -c "$file" -o "${file%.s}.o"
done

echo "[+] Compiling all .c files..."
# Tüm C dosyalarini (Freestanding / stdlib yok) derler
for file in src/*.c; do
    gcc -m32 -std=gnu99 -ffreestanding -O2 -Wall -Wextra -Wno-int-conversion -c "$file" -o "${file%.c}.o"
done

echo "[+] Linking binaries into SelinOS.bin..."
# Elde edilen tum .o uzantili parcalari birlesitirip RAM uzerinde 1MB konumuna dizer
gcc -m32 -T linker.ld -o SelinOS.bin -ffreestanding -O2 -nostdlib src/*.o -lgcc

# Multiboot başlığının zarar görüp görmediğini kontrol edin (GRUB testi)
if grub-file --is-x86-multiboot SelinOS.bin; then
  echo "[+] Multiboot header confirmed! SelinOS.bin is valid."
else
  echo "[-] ERROR: the file is not multiboot confirmed!"
  exit 1
fi

echo "[+] Creating ISO image (GRUB rescue)..."
# GRUB boot klasörlerini kur
mkdir -p isodir/boot/grub
# Kerneli hedefe tasi
cp SelinOS.bin isodir/boot/SelinOS.bin

# Grub menüsü
cat > isodir/boot/grub/grub.cfg << EOF
set timeout=5
set default=0
menuentry "SelinOS (Isletim Sistemi Tasarimi)" {
	multiboot /boot/SelinOS.bin
}
EOF

# ISO Dosyasına Dönüştür
grub-mkrescue -o SelinOS.iso isodir

# Temizlik (Object kalintilarini ve gecici dosyalari kaldir)
rm src/*.o
rm -rf SelinOS.bin isodir

echo "[+] SUCCESS: SelinOS.iso created successfully at Build output!"
