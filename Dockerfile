FROM debian:bookworm-slim

# OS Geliştirme için gereken GCC (multilib ile 32-bit derleme için), 
# NASM (assembly), ve Grub (ISO oluşturmak için) eklentileri kuruluyor.
RUN apt-get update && apt-get install -y \
    build-essential \
    gcc-multilib \
    nasm \
    grub-pc-bin \
    grub-common \
    xorriso \
    mtools \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
CMD ["bash", "build.sh"]
