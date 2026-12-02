# Copies build/dll/version.dll and the hero map file into the game folder, and the DLL into Elite_DLLs when the Elite
# mod is there, or takes them out again (spec loadout/seat-dll R1, R1a, R7). Never touches a version.dll that is not
# ours. A hero map file the player changed is kept beside the new one as .bak. The game must be closed.
# Usage: install_dll.ps1 [-Remove] [-Game <folder>]
param([switch]$Remove,
    [string]$Game = 'C:\Program Files (x86)\Steam\steamapps\common\Dawn of War II - Retribution')
$ErrorActionPreference = 'Stop'
$built = "$PSScriptRoot\..\..\build\dll\version.dll"
$heroes = "$PSScriptRoot\..\..\config\supremacy_heroes.txt"
$targets = @(Join-Path $Game 'version.dll')
if (Test-Path (Join-Path $Game 'Elite_DLLs')) { $targets += Join-Path $Game 'Elite_DLLs\supremacy.dll' }
$map = Join-Path $Game 'supremacy_heroes.txt'
if (Get-Process DOW2 -ErrorAction SilentlyContinue) { throw 'DOW2 is running' }
foreach ($target in $targets) {
    if ((Test-Path $target) -and -not (Select-String -Path $target -Pattern 'supremacy_dll.log' -SimpleMatch -Quiet)) {
        throw "$target is another program's file"
    }
}
if ($Remove) {
    foreach ($target in $targets) { if (Test-Path $target) { Remove-Item $target; "removed $target" } }
    return
}
foreach ($target in $targets) { Copy-Item $built $target -Force; "installed $target" }
if ((Test-Path $map) -and (Get-FileHash $map).Hash -ne (Get-FileHash $heroes).Hash) {
    Copy-Item $map "$map.bak" -Force
    "kept the previous hero map as $map.bak"
}
Copy-Item $heroes $map -Force
"installed $map"
