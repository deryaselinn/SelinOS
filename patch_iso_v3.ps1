# ============================================================
#  SelinOS ISO Binary Patcher v3 — Final Fix
#  GRUB config ve dosya adi duzeltmeleri
# ============================================================

$isoPath = "SelinOS.iso"
$bytes = [System.IO.File]::ReadAllBytes((Resolve-Path $isoPath).Path)
Write-Host "[+] ISO yuklendi: $($bytes.Length) byte" -ForegroundColor Green

function Replace-BytePattern {
    param([byte[]]$Data, [byte[]]$Find, [byte[]]$Replace, [string]$Label)
    if ($Find.Length -ne $Replace.Length) {
        Write-Host "[-] UZUNLUK HATASI: $Label ($($Find.Length) vs $($Replace.Length))" -ForegroundColor Red
        return 0
    }
    $count = 0
    for ($i = 0; $i -le $Data.Length - $Find.Length; $i++) {
        $match = $true
        for ($j = 0; $j -lt $Find.Length; $j++) {
            if ($Data[$i + $j] -ne $Find[$j]) { $match = $false; break }
        }
        if ($match) {
            for ($j = 0; $j -lt $Replace.Length; $j++) { $Data[$i + $j] = $Replace[$j] }
            $count++
            $i += $Find.Length - 1
        }
    }
    if ($count -gt 0) { Write-Host "[+] $Label : $count degisiklik" -ForegroundColor Green }
    else { Write-Host "[ ] $Label : bulunamadi" -ForegroundColor Yellow }
    return $count
}

$total = 0

# Fix 1: "SelOSS" -> "SelinO" (6 bytes -> 6 bytes) in file entries
# Bu dosya adlarinda "SelOSS.bin" -> "SelinO.bin" yapar
$total += (Replace-BytePattern $bytes ([System.Text.Encoding]::ASCII.GetBytes("SelOSS")) ([System.Text.Encoding]::ASCII.GetBytes("SelinO")) "'SelOSS' -> 'SelinO'")

# Fix 2: GRUB config - multiboot path duzeltmesi
# "/boot/SelinO.bin" zaten 16 byte, olduğu gibi kalabilir

# Fix 3: Son kalan "Emir" arama (guvenlik kontrolu)
$emirBytes = [System.Text.Encoding]::ASCII.GetBytes("Emir")
$emirCount = 0
for ($i = 0; $i -le $bytes.Length - 4; $i++) {
    if ($bytes[$i] -eq 0x45 -and $bytes[$i+1] -eq 0x6D -and $bytes[$i+2] -eq 0x69 -and $bytes[$i+3] -eq 0x72) {
        $emirCount++
        $start = [Math]::Max(0, $i - 5)
        $len = [Math]::Min(30, $bytes.Length - $start)
        $ctx = [System.Text.Encoding]::ASCII.GetString($bytes, $start, $len) -replace "[^\x20-\x7E]", "."
        Write-Host "[!] Kalan 'Emir' @ $i : ...$ctx..." -ForegroundColor Red
    }
}
if ($emirCount -eq 0) { Write-Host "[+] 'Emir' tamamen temizlendi!" -ForegroundColor Green }

# Yaz
Write-Host ""
if ($total -gt 0) {
    [System.IO.File]::WriteAllBytes((Resolve-Path $isoPath).Path, $bytes)
    Write-Host "[+] ISO guncellendi! Toplam: $total degisiklik" -ForegroundColor Green
}

# Son durum raporu
Write-Host ""
Write-Host "=== SON DURUM ===" -ForegroundColor Cyan
$text = [System.Text.Encoding]::ASCII.GetString($bytes)
$idx = $text.IndexOf("menuentry")
if ($idx -ge 0) {
    $ctx = $text.Substring($idx, [Math]::Min(120, $text.Length - $idx)) -replace "[^\x20-\x7E]","."
    Write-Host "GRUB Menu: $ctx" -ForegroundColor White
}
$idx2 = $text.IndexOf("SelinO")
if ($idx2 -ge 0) {
    $ctx2 = $text.Substring([Math]::Max(0,$idx2-5), [Math]::Min(30, $text.Length - [Math]::Max(0,$idx2-5))) -replace "[^\x20-\x7E]","."
    Write-Host "Kernel File: $ctx2" -ForegroundColor White
}
