# ============================================================
#  SelinOS ISO — Splash ASCII Art Patcher
#  "EmirOS" ASCII logosunu "SelinOS" ile degistir
# ============================================================

$isoPath = "SelinOS.iso"
$bytes = [System.IO.File]::ReadAllBytes((Resolve-Path $isoPath).Path)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)
Write-Host "[+] ISO yuklendi: $($bytes.Length) byte" -ForegroundColor Green

function Patch-String {
    param([byte[]]$Data, [string]$Find, [string]$Replace, [string]$Label)
    
    $findBytes = [System.Text.Encoding]::ASCII.GetBytes($Find)
    $replaceBytes = [System.Text.Encoding]::ASCII.GetBytes($Replace)
    
    if ($findBytes.Length -ne $replaceBytes.Length) {
        Write-Host "[-] UZUNLUK UYUMSUZ: $Label ($($findBytes.Length) vs $($replaceBytes.Length))" -ForegroundColor Red
        return 0
    }
    
    $asciiText = [System.Text.Encoding]::ASCII.GetString($Data)
    $idx = $asciiText.IndexOf($Find)
    $count = 0
    while ($idx -ge 0) {
        for ($j = 0; $j -lt $replaceBytes.Length; $j++) {
            $Data[$idx + $j] = $replaceBytes[$j]
        }
        $count++
        Write-Host "[+] $Label @ offset $idx" -ForegroundColor Green
        $asciiText = [System.Text.Encoding]::ASCII.GetString($Data)
        $idx = $asciiText.IndexOf($Find)
    }
    if ($count -eq 0) { Write-Host "[ ] $Label : bulunamadi" -ForegroundColor Yellow }
    return $count
}

$total = 0

# === SPLASH EKRANI ASCII ART (EmirOS -> SelinOS) ===
# Eski EmirOS splash logosu (offset ~162658):
#   ______           _ck___ _____
#  |  ____|         (_) __ \ / ____|
#  | |__   _ __ ___  _ |  | | (___
#  |  __| | '_ ` _ \| ||  | |\___ \
#  | |____| | | | | | || |__| |____) |
#  |______|_| |_| |_|_| \____/|_____/

# Yeni SelinOS logosu (ayni uzunlukta satirlar):
$total += (Patch-String $bytes "  ______           _ck___ _____" "  ____       _ _        ___  ____" "Splash Line 1")
$total += (Patch-String $bytes " |  ____|         (_) __ \ / ____|" " / ___|  ___| (_)_ __  / _ \/ ___|" "Splash Line 2")
$total += (Patch-String $bytes " | |__   _ __ ___  _ |  | | (___" " \___ \ / _ \| | | '_ \| | |\___ \" "Splash Line 3")
$total += (Patch-String $bytes " |  __| | '_ ` _ \| ||  | |\___ \" "  ___) |  __/| | | | | | |_| |___)" "Splash Line 4")
$total += (Patch-String $bytes " | |____| | | | | | || |__| |____) |" " |____/ \___|_|_|_| |_|\___/|____/ " "Splash Line 5")
$total += (Patch-String $bytes " |______|_| |_| |_|_| \____/|_____/" "                                   " "Splash Line 6")

# === NEOFETCH ASCII ART (EmirOS -> SelinOS) ===  
# offset ~147933
$total += (Patch-String $bytes "  ______ __  __ _____" "  ____       _ _    _" "Neofetch Line 1")
$total += (Patch-String $bytes " |  ____|  \/  |  __  \" " / ___|  ___| (_)_ \" "Neofetch Line 2")
$total += (Patch-String $bytes " | |__  | \  / | |  | |" " \___ \ / _ \| | | '\" "Neofetch Line 3")
$total += (Patch-String $bytes " |  __| | |\/| | |  | |" "  ___) |  __/| | | | " "Neofetch Line 4")
$total += (Patch-String $bytes " | |____| |  | | |__| |" " |____/ \___|_|_|_| |" "Neofetch Line 5")
$total += (Patch-String $bytes " |______|_|  |_|_____/" " SelinOS v3.5 PRO    " "Neofetch Line 6")

Write-Host ""
Write-Host "Toplam: $total degisiklik" -ForegroundColor Cyan

if ($total -gt 0) {
    [System.IO.File]::WriteAllBytes((Resolve-Path $isoPath).Path, $bytes)
    Write-Host "[+] ISO guncellendi!" -ForegroundColor Green
} else {
    Write-Host "[-] Hicbir degisiklik yapilamadi" -ForegroundColor Red
}
