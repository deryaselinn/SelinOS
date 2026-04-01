@echo off
setlocal

echo.
echo ========================================================
echo       SelinOS QEMU Test Emulatoru (v3.5)
echo ========================================================
echo.

set "ISO_FILE=SelinOS.iso"

if not exist "%ISO_FILE%" (
    echo [-] %ISO_FILE% bulunamadi!
    echo [-] Lutfen once build.bat'i calistirarak derleyin.
    pause
    exit /b
)

REM Oncelikli QEMU yollari (C ve D suruculerinde)
set "QEMU_EXE="

if exist "D:\qemu\qemu-system-i386.exe" (
    set "QEMU_EXE=D:\qemu\qemu-system-i386.exe"
) else if exist "C:\Program Files\qemu\qemu-system-i386.exe" (
    set "QEMU_EXE=C:\Program Files\qemu\qemu-system-i386.exe"
) else if exist "C:\Program Files (x86)\qemu\qemu-system-i386.exe" (
    set "QEMU_EXE=C:\Program Files (x86)\qemu\qemu-system-i386.exe"
) else if exist "C:\qemu\qemu-system-i386.exe" (
    set "QEMU_EXE=C:\qemu\qemu-system-i386.exe"
) else (
    REM PATH'te ara
    for /f "delims=" %%i in ('where qemu-system-i386.exe 2^>nul') do (
        set "QEMU_EXE=%%i"
    )
)

if "%QEMU_EXE%"=="" (
    echo [-] QEMU ^(qemu-system-i386.exe^) bulunamadi!
    echo [*] Lutfen QEMU'nun yuklu oldugundan ve PATH'e eklendiginden emin olun.
    echo [*] Buldugumuz suruculer: C: ve D:
    echo [*] Not: QEMU'yu D:\qemu altinda ariyoruz.
    pause
    exit /b
)

echo [+] QEMU bulundu: "%QEMU_EXE%"
echo [*] SelinOS baslatiliyor...
echo.

REM Komutu tirnak icinde calistir
"%QEMU_EXE%" -cdrom "%ISO_FILE%" -m 128M -vga std

echo.
echo [*] QEMU Kapatildi.
pause
