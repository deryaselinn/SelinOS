@echo off
echo.
echo ========================================================
echo       SelinOS (Kernel - C / Assembly) Derleyicisi
echo ========================================================
echo.
echo [*] Derleme Altyapisi (Bootloader, GCC...) Kuruluyor...
docker build -t selinos-compiler .

echo.
echo [*] Isletim Sistemi (SelinOS.iso) C dilinden derleniyor...
echo ========================================================
docker run --rm -v "%cd%:/build" selinos-compiler
echo ========================================================
echo.

IF EXIST SelinOS.iso (
    echo [+] ISLEM BASARILI!
    echo [+] SelinOS.iso projenin ana dizininde olusturuldu.
    echo [+] Emulator (QEMU) ile test edilebilir.
) ELSE (
    echo [-] ISLEM BASARISIZ! Hatalari kontrol edin.
)

pause
