# SelinOS Splash Patcher v2 — Kesin uzunluk eslesmeli
$isoPath = "SelinOS.iso"
$bytes = [System.IO.File]::ReadAllBytes((Resolve-Path $isoPath).Path)
Write-Host "[+] ISO: $($bytes.Length) byte" -ForegroundColor Green

function Patch-Exact {
    param([byte[]]$Data, [string]$Find, [string]$Replace, [string]$Label)
    # Replace'i Find uzunluguna esitle (kisa ise boslukla doldur, uzunsa kes)
    if ($Replace.Length -lt $Find.Length) {
        $Replace = $Replace + (" " * ($Find.Length - $Replace.Length))
    } elseif ($Replace.Length -gt $Find.Length) {
        $Replace = $Replace.Substring(0, $Find.Length)
    }
    $findB = [System.Text.Encoding]::ASCII.GetBytes($Find)
    $replB = [System.Text.Encoding]::ASCII.GetBytes($Replace)
    $txt = [System.Text.Encoding]::ASCII.GetString($Data)
    $idx = $txt.IndexOf($Find)
    $count = 0
    while ($idx -ge 0) {
        for ($j = 0; $j -lt $replB.Length; $j++) { $Data[$idx + $j] = $replB[$j] }
        $count++
        Write-Host "[+] $Label @ $idx ($($Find.Length) bytes)" -ForegroundColor Green
        $txt = [System.Text.Encoding]::ASCII.GetString($Data)
        $idx = $txt.IndexOf($Find)
    }
    if ($count -eq 0) { Write-Host "[ ] $Label bulunamadi" -ForegroundColor Yellow }
    return $count
}

$t = 0

# SPLASH LOGO (offset ~162658)
# Satir 1: 31 byte
$t += (Patch-Exact $bytes "  ______           _ck___ _____" " ____       _ _       ___  ____" "Splash1")
# Satir 3: 32 byte
$t += (Patch-Exact $bytes " | |__   _ __ ___  _ |  | | (___" " \___ \ / _ \| | |'_ \| | |\___ \" "Splash3")
# Satir 4: 32 byte
$t += (Patch-Exact $bytes " |  __| | '_ ` _ \| ||  | |\___ \" "  ___) |  __/| | | | || |_||___)" "Splash4")
# Satir 5: 36 byte
$t += (Patch-Exact $bytes " | |____| | | | | | || |__| |____) |" " |____/ \___|_|_|_| |_|\___/|____/  " "Splash5")

# NEOFETCH LOGO (offset ~147933)
# Satirlar 23 byte
$t += (Patch-Exact $bytes " |  ____|  \/  |  __  \" " / ___|  ___| (_)_ __\" "Neo2")
$t += (Patch-Exact $bytes " | |__  | \  / | |  | |" " \___ \ / _ \| | | '_ " "Neo3")
$t += (Patch-Exact $bytes " |  __| | |\/| | |  | |" "  ___) |  __/| | | | |" "Neo4")
$t += (Patch-Exact $bytes " | |____| |  | | |__| |" " |____/ \___|_|_|_| |_" "Neo5")
$t += (Patch-Exact $bytes " |______|_|  |_|_____/" "  SelinOS v3.5 PRO    " "Neo6")

Write-Host "`nToplam: $t" -ForegroundColor Cyan
if ($t -gt 0) {
    [System.IO.File]::WriteAllBytes((Resolve-Path $isoPath).Path, $bytes)
    Write-Host "[+] ISO yazildi!" -ForegroundColor Green
}
