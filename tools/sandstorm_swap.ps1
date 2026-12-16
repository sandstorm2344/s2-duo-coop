# NOLA Sandstorm: put a NOLA Sandstorm build over a NOLA v1.6.1 install (and take it back off).
#
# Before: install NOLA v1.6.1 with its install.bat (Steam friends). It sets up the UE4SS loader, the data pak and
# C:\nola_bridge\flags.txt; NOLA Sandstorm only replaces the mod DLL, the UE4SS DLL it was built with, and the title art.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File sandstorm_swap.ps1 -Build <folder>   # swap in
#   powershell -NoProfile -ExecutionPolicy Bypass -File sandstorm_swap.ps1 -Restore          # put NOLA's files back
#
# <folder> holds NolaNative.dll and UE4SS.dll (the s2-duo-coop-dll-* artifact of the build workflow) and, if present,
# nola_title.png. Every replaced file is copied first to <Win64>\sandstorm_backup\<time>\. Close the game first.

param(
    [string]$Build = "",
    [string]$Game = "",
    [switch]$Restore
)

$ErrorActionPreference = 'Stop'

function Find-Game {
    $roots = @()
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
    if ($steam) {
        $roots += $steam
        $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'
        if (Test-Path $vdf) {
            foreach ($m in (Select-String -Path $vdf -Pattern '"path"\s+"([^"]+)"')) { $roots += $m.Matches[0].Groups[1].Value.Replace('\\', '\') }
        }
    }
    foreach ($r in $roots) {
        $g = Join-Path $r 'steamapps\common\S.T.A.L.K.E.R. 2 Heart of Chornobyl'
        if (Test-Path (Join-Path $g 'Stalker2\Binaries\Win64')) { return $g }
    }
    return ''
}

if (-not $Game) { $Game = Find-Game }
if (-not $Game) { throw 'Game folder not found: pass -Game "<...\S.T.A.L.K.E.R. 2 Heart of Chornobyl>"' }
$win64 = Join-Path $Game 'Stalker2\Binaries\Win64'
$ue = Join-Path $win64 'ue4ss'
$targets = @{
    'NolaNative.dll' = Join-Path $ue 'Mods\NolaNative\dlls\main.dll'
    'UE4SS.dll'      = Join-Path $ue 'UE4SS.dll'
    'nola_title.png' = Join-Path $ue 'Mods\NolaNative\assets\nola_title.png'
}
if (Get-Process -Name 'Stalker2-Win64-Shipping' -ErrorAction SilentlyContinue) { throw 'Close the game first.' }
if (-not (Test-Path $targets['NolaNative.dll'])) { throw 'NOLA is not installed in this game folder: run NOLA v1.6.1 install.bat first.' }
$backups = Join-Path $win64 'sandstorm_backup'

if ($Restore) {
    $last = Get-ChildItem $backups -Directory -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -First 1
    if (-not $last) { Write-Host 'No sandstorm_backup found: nothing to restore.'; exit 1 }
    foreach ($k in $targets.Keys) {
        $b = Join-Path $last.FullName $k
        if (Test-Path $b) { Copy-Item $b $targets[$k] -Force; Write-Host ('[ok] restored ' + $targets[$k]) }
    }
    Write-Host ('NOLA files from the first backup (' + $last.Name + ') are back.')
    exit 0
}

if (-not $Build -or -not (Test-Path (Join-Path $Build 'NolaNative.dll')) -or -not (Test-Path (Join-Path $Build 'UE4SS.dll'))) {
    throw 'Pass -Build <folder> holding NolaNative.dll and UE4SS.dll from the s2-duo-coop build.'
}
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$bdir = Join-Path $backups $stamp
New-Item -ItemType Directory -Force $bdir | Out-Null
foreach ($k in $targets.Keys) {
    $src = Join-Path $Build $k
    if (-not (Test-Path $src)) { continue }
    if (Test-Path $targets[$k]) { Copy-Item $targets[$k] (Join-Path $bdir $k) -Force }
    Copy-Item $src $targets[$k] -Force
    Write-Host ('[ok] ' + $k + ' -> ' + $targets[$k])
}
Write-Host ('Backup of the replaced files: ' + $bdir)
Write-Host 'Done. Start the game: the main menu shows NOLA Sandstorm. To undo: run this script with -Restore.'
