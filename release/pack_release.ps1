# Writes the release zip a player unpacks into the game folder (spec repo/release). Never writes into the game.
# Usage: pack_release.ps1 [-Version 0.1] [-Game <folder>] [-Dll <file>] [-Out <folder>]   (-Dll skips the DLL build)
param(
    [string]$Version = '0.1',
    [string]$Game = 'C:\Program Files (x86)\Steam\steamapps\common\Dawn of War II - Retribution',
    [string]$Dll,
    [string]$Out = "$PSScriptRoot\out")
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$maps = 'sup_selenon', 'sup_capitol', 'sup_fortress'
$pvp = 'GameAssets/Data/maps/pvp'
$builder = "$root\tools\mode\build_map_scar.js"

function Resolve-FullPath([string]$Path) {
    [IO.Path]::GetFullPath($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Path)).TrimEnd('\')
}

# What is copied as it is: path in the zip = source file.
function Get-CopiedFiles([string]$DllFile) {
    $files = [ordered]@{
        'version.dll'              = $DllFile
        'Elite_DLLs/supremacy.dll' = $DllFile   # Elite's loader loads from here (R11)
        'supremacy_heroes.txt'     = "$root\config\supremacy_heroes.txt"
    }
    foreach ($name in 'play_supremacy.bat', 'play_supremacy_elite.bat', 'supremacy_README.txt') {
        $files[$name] = "$PSScriptRoot\files\$name"
    }
    foreach ($map in $maps) {
        foreach ($name in "$map.info", "$map.scenario", "$map.scenariomarker", "${map}_ID.scar", "${map}_mm.dds") {
            $files["$pvp/$name"] = "$Game\$pvp/$name"
        }
    }
    $win = 'GameAssets/Data/Simulation/Scar/WinConditions/sp_win.scar'
    $files[$win] = "$Game\$win"
    $files
}

function Invoke-Builder([string[]]$Arguments) {
    node $builder @Arguments
    if ($LASTEXITCODE -ne 0) { throw "build_map_scar $Arguments failed" }
}

function Write-Manifest([string]$Folder) {
    $commit = git -C $root rev-parse HEAD
    if ($LASTEXITCODE -ne 0) { throw 'no commit to name' }
    if (git -C $root status --porcelain --untracked-files=no) { $commit = "$commit uncommitted changes" }
    $lines = Get-ChildItem -LiteralPath $Folder -Recurse -File | Sort-Object FullName | ForEach-Object {
        $name = $_.FullName.Substring($Folder.Length + 1).Replace('\', '/')
        '{0} {1} {2}' -f (Get-FileHash -LiteralPath $_.FullName).Hash.ToLower(), $_.Length, $name
    }
    [IO.File]::WriteAllLines("$Folder\supremacy_manifest.txt", [string[]](@("commit $commit") + $lines))
}

# Entry by entry: names must use "/".
function Write-Zip([string]$Folder, [string]$Zip) {
    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::Open($Zip, 'Create')
    try {
        foreach ($file in Get-ChildItem -LiteralPath $Folder -Recurse -File) {
            $name = $file.FullName.Substring($Folder.Length + 1).Replace('\', '/')
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $file.FullName, $name, 'Optimal') |
                Out-Null
        }
    }
    finally { $archive.Dispose() }
}

try {
    $Game = Resolve-FullPath $Game
    $Out = Resolve-FullPath $Out
    if ("$Out\".StartsWith("$Game\", [StringComparison]::OrdinalIgnoreCase)) { throw 'the out folder is in the game' }

    $build = -not $Dll
    if ($build) { $Dll = "$root\build\dll\version.dll" } else { $Dll = Resolve-FullPath $Dll }
    $files = Get-CopiedFiles $Dll
    # The built DLL is checked after the build; everything else before it.
    $missing = @($files.Values | Where-Object { -not ($build -and $_ -eq $Dll) } |
        Where-Object { -not (Test-Path -LiteralPath $_) })
    if ($missing) { throw "missing:`n$($missing -join "`n")" }
    if ($build) { & "$root\tools\dll\build_dll.ps1" | Out-Host }
    if (-not (Test-Path -LiteralPath $Dll)) { throw "missing: $Dll" }

    New-Item -ItemType Directory -Force $Out | Out-Null
    $stage = "$Out\supremacy-$Version.staging"
    $unfinished = "$Out\supremacy-$Version.unfinished"
    foreach ($left in $stage, $unfinished) {
        if (Test-Path -LiteralPath $left) { Remove-Item -LiteralPath $left -Recurse -Force }
    }
    foreach ($name in $files.Keys) {
        $to = "$stage\$($name.Replace('/', '\'))"
        New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null
        Copy-Item -LiteralPath $files[$name] -Destination $to
    }
    Invoke-Builder '--mode', $stage
    foreach ($map in $maps) { Invoke-Builder "$stage\$($pvp.Replace('/', '\'))\$map.scar" }
    Write-Manifest $stage

    $zip = "$Out\supremacy-$Version.zip"
    Write-Zip $stage $unfinished
    Move-Item -LiteralPath $unfinished -Destination $zip -Force
    Remove-Item -LiteralPath $stage -Recurse -Force
    "packed $zip ($((Get-Item -LiteralPath $zip).Length) bytes)"
}
catch {
    "FAILED: $($_.Exception.Message)"
    exit 1
}
