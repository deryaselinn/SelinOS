# ============================================================
#  SelinOS ISO Binary Patcher v2 — Kapsamli Tarama
#  ISO icerisindeki TUM "EmirOS", "Emir", "SelOSS" izlerini bulur
# ============================================================

$isoPath = "SelinOS.iso"
$bytes = [System.IO.File]::ReadAllBytes((Resolve-Path $isoPath).Path)
Write-Host "[+] ISO yuklendi: $($bytes.Length) byte" -ForegroundColor Green

# Ilk once mevcut durumu kontrol et
$isoText = [System.Text.Encoding]::ASCII.GetString($bytes)

# Hangi string kalintilari var?
$patterns = @("EmirOS", "Emir_", "SelOSS", "emirOS", "emiros", "EMIROS")
foreach ($p in $patterns) {
    $idx = $isoText.IndexOf($p)
    if ($idx -ge 0) {
        $context = $isoText.Substring([Math]::Max(0,$idx-10), [Math]::Min(40, $isoText.Length - [Math]::Max(0,$idx-10)))
        $context = $context -replace "`0", "." -replace "[^\x20-\x7E]", "."
        Write-Host "[!] '$p' bulundu @ offset $idx -> ...$context..." -ForegroundColor Red
    }
}

# "Emir" kelimesinin tum gecislerini bul
Write-Host ""
Write-Host "[*] 'Emir' iceren tum bolgeler taraniyor..." -ForegroundColor Cyan
$searchBytes = [System.Text.Encoding]::ASCII.GetBytes("Emir")
$positions = @()
for ($i = 0; $i -le $bytes.Length - 4; $i++) {
    if ($bytes[$i] -eq 0x45 -and $bytes[$i+1] -eq 0x6D -and $bytes[$i+2] -eq 0x69 -and $bytes[$i+3] -eq 0x72) {
        $start = [Math]::Max(0, $i - 5)
        $len = [Math]::Min(30, $bytes.Length - $start)
        $ctx = [System.Text.Encoding]::ASCII.GetString($bytes, $start, $len) -replace "[^\x20-\x7E]", "."
        Write-Host "  offset $i : ...$ctx..." -ForegroundColor Yellow
        $positions += $i
    }
}
Write-Host ""
Write-Host "[+] Toplam 'Emir' gecisi: $($positions.Count)" -ForegroundColor Cyan

# Simdi "SelOSS" kalintilari
Write-Host ""
Write-Host "[*] 'SelOSS' kalintilari taraniyor..." -ForegroundColor Cyan
$selossBytes = [System.Text.Encoding]::ASCII.GetBytes("SelOSS")
for ($i = 0; $i -le $bytes.Length - 6; $i++) {
    $match = $true
    for ($j = 0; $j -lt 6; $j++) {
        if ($bytes[$i + $j] -ne $selossBytes[$j]) { $match = $false; break }
    }
    if ($match) {
        $start = [Math]::Max(0, $i - 5)
        $len = [Math]::Min(40, $bytes.Length - $start)
        $ctx = [System.Text.Encoding]::ASCII.GetString($bytes, $start, $len) -replace "[^\x20-\x7E]", "."
        Write-Host "  offset $i : ...$ctx..." -ForegroundColor Yellow
    }
}

Write-Host ""
Write-Host "=== Tarama Tamamlandi ===" -ForegroundColor Green
