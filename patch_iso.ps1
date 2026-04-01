# ============================================================
#  SelinOS ISO Binary Patcher
#  EmirOS -> SelinOS (binary-level string replacement)
# ============================================================

$isoPath = "SelinOS.iso"

if (!(Test-Path $isoPath)) {
    Write-Host "[-] ISO dosyasi bulunamadi: $isoPath" -ForegroundColor Red
    exit 1
}

Write-Host "[*] ISO dosyasi okunuyor..." -ForegroundColor Cyan
$bytes = [System.IO.File]::ReadAllBytes((Resolve-Path $isoPath).Path)
Write-Host "[+] ISO boyutu: $($bytes.Length) byte" -ForegroundColor Green

function Find-And-Replace {
    param(
        [byte[]]$Data,
        [byte[]]$Find,
        [byte[]]$Replace,
        [string]$Label
    )
    
    if ($Find.Length -ne $Replace.Length) {
        Write-Host "[-] HATA: $Label - Uzunluklar esit degil ($($Find.Length) vs $($Replace.Length))" -ForegroundColor Red
        return 0
    }
    
    $count = 0
    for ($i = 0; $i -le $Data.Length - $Find.Length; $i++) {
        $match = $true
        for ($j = 0; $j -lt $Find.Length; $j++) {
            if ($Data[$i + $j] -ne $Find[$j]) {
                $match = $false
                break
            }
        }
        if ($match) {
            for ($j = 0; $j -lt $Replace.Length; $j++) {
                $Data[$i + $j] = $Replace[$j]
            }
            $count++
            $i += $Find.Length - 1  # skip past replacement
        }
    }
    
    if ($count -gt 0) {
        Write-Host "[+] $Label : $count degisiklik yapildi" -ForegroundColor Green
    } else {
        Write-Host "[ ] $Label : bulunamadi" -ForegroundColor Yellow
    }
    return $count
}

$totalChanges = 0

# === PATTERN 1: " EmirOS" (7 bytes) -> "SelinOS" (7 bytes) ===
# Leading space is consumed by the 'S' in SelinOS. Handles most cases.
# " EmirOS Shell" -> "SelinOS Shell" (space after EmirOS is preserved)
$p1_find    = [System.Text.Encoding]::ASCII.GetBytes(" EmirOS")
$p1_replace = [System.Text.Encoding]::ASCII.GetBytes("SelinOS")
$totalChanges += (Find-And-Replace $bytes $p1_find $p1_replace "' EmirOS' -> 'SelinOS'")

# === PATTERN 2: "EmirOS " (7 bytes) -> "SelinOS" (7 bytes) ===
# Trailing space consumed. For strings starting with "EmirOS ".
$p2_find    = [System.Text.Encoding]::ASCII.GetBytes("EmirOS ")
$p2_replace = [System.Text.Encoding]::ASCII.GetBytes("SelinOS")
$totalChanges += (Find-And-Replace $bytes $p2_find $p2_replace "'EmirOS ' -> 'SelinOS'")

# === PATTERN 3: " Emir" + null (6 bytes) -> "Selin" + null (6 bytes) ===
# Handles "Gelistirici: Emir\0" -> "Gelistirici:Selin\0"
$p3_find    = [byte[]]@(0x20, 0x45, 0x6D, 0x69, 0x72, 0x00)  # " Emir\0"
$p3_replace = [byte[]]@(0x53, 0x65, 0x6C, 0x69, 0x6E, 0x00)  # "Selin\0"
$totalChanges += (Find-And-Replace $bytes $p3_find $p3_replace "' Emir\\0' -> 'Selin\\0'")

# === PATTERN 4: " Emir\n" (6 bytes) -> "Selin\n" (6 bytes) ===
$p4_find    = [byte[]]@(0x20, 0x45, 0x6D, 0x69, 0x72, 0x0A)  # " Emir\n"
$p4_replace = [byte[]]@(0x53, 0x65, 0x6C, 0x69, 0x6E, 0x0A)  # "Selin\n"
$totalChanges += (Find-And-Replace $bytes $p4_find $p4_replace "' Emir\\n' -> 'Selin\\n'")

# === PATTERN 5: "EMIR" -> "SELI" (4 bytes each, same length) ===
$p5_find    = [System.Text.Encoding]::ASCII.GetBytes("EMIR")
$p5_replace = [System.Text.Encoding]::ASCII.GetBytes("SELI")
$totalChanges += (Find-And-Replace $bytes $p5_find $p5_replace "'EMIR' -> 'SELI'")

# === PATTERN 6: "Emir_" or "emir" remaining instances ===
# "EmirOS" without space (6 bytes) -> "SelOS" + next byte preserved
# This catches any remaining standalone "EmirOS" followed by non-space
$p6_find    = [System.Text.Encoding]::ASCII.GetBytes("EmirOS")
$p6_replace = [System.Text.Encoding]::ASCII.GetBytes("SelOSS")
$totalChanges += (Find-And-Replace $bytes $p6_find $p6_replace "'EmirOS' -> 'SelOSS' (fallback)")

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  Toplam degisiklik: $totalChanges" -ForegroundColor White
Write-Host "========================================" -ForegroundColor Cyan

if ($totalChanges -gt 0) {
    Write-Host "[*] Yamalanan ISO dosyasi yaziliyor..." -ForegroundColor Cyan
    [System.IO.File]::WriteAllBytes((Resolve-Path $isoPath).Path, $bytes)
    Write-Host "[+] BASARILI! ISO yamalandi." -ForegroundColor Green
} else {
    Write-Host "[ ] Degistirilecek bir sey bulunamadi." -ForegroundColor Yellow
}
