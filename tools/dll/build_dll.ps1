# Builds src/dll into build/dll/version.dll (MSVC 2019 x86, static CRT) and runs the C++ tests (spec
# loadout/seat-dll). Prints error lines, test lines and the result. Usage: build_dll.ps1 [-TestsOnly]
param([switch]$TestsOnly)
$root = "$(Resolve-Path "$PSScriptRoot\..\..")"
$out = "$root\build\dll"
New-Item -ItemType Directory -Force $out | Out-Null
$vc = Get-ChildItem 'C:\Program Files (x86)\Microsoft Visual Studio\2019\*\VC\Auxiliary\Build\vcvars32.bat' |
    Select-Object -First 1 -ExpandProperty FullName
if (-not $vc) { throw 'no vcvars32.bat' }
# Every folder of src/dll is on the include path, so an include names only the file.
$includes = (Get-ChildItem "$root\src\dll" -Directory | ForEach-Object { "/I`"$($_.FullName)`"" }) -join ' '
$flags = "/nologo /O2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS $includes"
$sourceFiles = Get-ChildItem "$root\src\dll" -Recurse -Filter *.cpp
$testFiles = Get-ChildItem "$root\tests\src\dll" -Recurse -Filter *_test.cpp

function Invoke-Compiler([string]$Arguments) {
    $lines = cmd /c "`"$vc`" >nul && cd /d `"$out`" && cl $flags $Arguments"
    if ($LASTEXITCODE -ne 0) { $lines | Select-String 'error' | Select-Object -First 15; throw 'compile failed' }
}

# Each test and the modules it needs.
$tests = [ordered]@{
    seat_choice     = 'seat_choice', 'received_loadouts', 'unit_path'
    tls_flow        = 'tls_flow'
    lobby_gear      = 'lobby_gear'
    held_pick       = 'held_pick'
    save_rule       = 'lobby_gear'
    army_rule       = @()
    save_name       = @()
    hero_match      = 'hero_match', 'hero_map', 'unit_path'
    hero_map        = 'hero_map', 'hero_match', 'unit_path'
    unit_path       = 'unit_path'
    launch_option   = 'launch_option'
    loadout_message = 'loadout_message', 'received_loadouts', 'unit_path'
    sent_heroes     = 'sent_heroes', 'unit_path'
    mock_player     = 'mock_player'
    dds_image       = 'dds_image'
    overlay_layout  = 'overlay_layout'
    hud_feed        = 'hud_feed'
    hud_layout      = 'hud_layout', 'hud_toggle', 'overlay_layout'
    hud_toggle      = 'hud_toggle', 'overlay_layout'
}
foreach ($name in $tests.Keys) {
    $modules = ($tests[$name] | ForEach-Object {
        $file = $sourceFiles | Where-Object Name -eq "$_.cpp"
        if (-not $file) { throw "no source $_.cpp" }
        "`"$($file.FullName)`""
    }) -join ' '
    $test = $testFiles | Where-Object Name -eq "${name}_test.cpp"
    if (-not $test) { throw "no test ${name}_test.cpp" }
    Invoke-Compiler "`"$($test.FullName)`" $modules /Fe:${name}_test.exe"
    & "$out\${name}_test.exe"
    if ($LASTEXITCODE -ne 0) { throw "$name`: $LASTEXITCODE test(s) failed" }
}
if ($TestsOnly) { return }

# The textures in assets/ui travel inside the DLL when the sources come with them (spec ui/menu-skin R5).
$resources = ''
if (Test-Path "$root\assets\ui\*.dds") {
    $lines = cmd /c "`"$vc`" >nul && rc /nologo /i `"$root\assets\ui`" /fo `"$out\ui_textures.res`" `"$root\src\dll\ui\ui_textures.rc`""
    if ($LASTEXITCODE -ne 0) { $lines | Select-Object -First 10; throw 'resource compile failed' }
    $resources = 'ui_textures.res'
} else { 'no assets\ui textures: building without them' }

$sources = ($sourceFiles | ForEach-Object { "`"$($_.FullName)`"" }) -join ' '
Invoke-Compiler "/LD $sources $resources /Fe:version.dll /link user32.lib shell32.lib gdi32.lib advapi32.lib"
"built $out\version.dll ($((Get-Item "$out\version.dll").Length) bytes)"
