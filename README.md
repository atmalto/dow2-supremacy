# Supremacy

A supremacy skirmish mode for Dawn of War II: Retribution (Steam): players fight with their Last Stand heroes and wargear.
It works in the base DoW2 Retribution, with custom mods and with Elite.

It is a `version.dll` beside `DOW2.exe`, a hero map, and game-mode scripts carried by the `sup_` maps.

## Install
1. Close the game. Unzip the release into the game folder (the one with `DOW2.exe`). It holds `version.dll`,
   `Elite_DLLs\supremacy.dll` (the same file, for Elite), `supremacy_heroes.txt`, two launchers and the `sup_` maps.
2. Elite only: run `Elite.exe` once and close the game it opens. Run it again after Steam verifies the game files,
   which removes Elite's loader.
3. Start `play_supremacy.bat`. Elite: `play_supremacy_elite.bat`. Custom mod: `play_supremacy.bat -modname <mod>`.

Start the game with these launchers: they go through Steam. A game started directly (`DOW2.exe`, or `Elite.exe`, which
starts it itself without `-supremacy`) could not log in online in our tests.

## Play
1. Open a skirmish lobby: **Select Hero** > army and hero > Ready opens the Last Stand gear of the matching hero over
   the lobby;
2. Pick a `sup_` map, any Victory Condition except Annihilate (it removes the points), and Start Skirmish.
3. Humans on one team, AI on the other. Note: an AI on your team also gets the AI bonus. Up to 3 a side.

Rules:
- Current win rule: hold all three victory points for 2 minutes. Loss: if you dont manage to  hold all three by 40 minutes.
- Tier 2 and tier 3 upgrades at 10 and 20 minutes; can't be purchased.
- Events from 12 minutes, every 8 minutes: The Host, a Leman Russ column flank attack, an artillery strike.
- Config is in `config\supremacy.scar`.

## Hero map
`supremacy_heroes.txt` maps which Last Stand hero each skirmish hero gets. A hero with no line isnt mapped. All clients must have the same copy.

A hero a custom mod adds needs a line `<skirmish unit blueprint> = <Last Stand unit blueprint>`. Of several lines for one
skirmish hero, the first whose Last Stand hero the running mod has counts. Example, testMod's Warlock
(`play_supremacy.bat -modname testMod`):

```
sbps\pvp\race_eldar\heroes\eld_warlock = sbps\core\race_eldar\warlock
sbps\pvp\race_eldar\heroes\eld_warlock = sbps\core\race_eldar\survive\farseer_hero
```

## Elite
- `Elite.exe` copies Elite's `Profiler.dll`, `fmodex.dll` and `Shark.dll` over the game's. Elite's `Profiler.dll` then
  loads the DLLs in `Elite_DLLs` (named by `Elite.config`): Elite's own patches and `supremacy.dll`.
- Tau Last Stand heroes (xv8, ethereal): the two Tau lines of the hero map apply after you add the representative
  Ethereal model to `tuning_info.last_stand.heroes` and the `core\survive` sbps folders.
- Tested with Elite 3.2.1: a match started with Supremacy and the gear screen worked, and one full match ran to its end.
  Three test starts crashed (loading the match twice, hero selection once), all with debugging tools attached; starts
  without them have not crashed so far. The cause is not found.
- The wargear save has not been tried with Elite's loader.

## Wargear
Wargear is saved with the game's own Last Stand save when the gear screen closes. The save holds the heroes of the mod
that is running, so saving under one mod drops the gear of heroes only another mod has (read from the code, not tried).

## Problems
- Log: `Documents\My Games\Dawn of War II - Retribution\Logfiles\supremacy_dll.log`. No log means the DLL was not
  loaded (Elite: `Elite_DLLs\supremacy.dll`).
- A Windows compatibility entry for `DOW2.exe` containing `$IgnoreFreeLibrary<renderdoc.dll>` stops the DLL from
  loading.
- A second player receiving your loadout has not been shown.
- `sup_` maps are listed with `-dev`, which greys the main menu's Last Stand button.

## Building from source
Needs Visual Studio 2019 C++ (x86) and Node.
- `tools\dll\build_dll.ps1` builds `build\dll\version.dll` and runs the C++ tests. `node --test "tests/**/*.test.js"`
  runs the script tests.
- `tools\dll\install_dll.ps1` copies the build and the hero map into the game folder (`-Remove` takes them out,
  `-Game <folder>` for another install).
- `node tools\mode\build_map_scar.js --mode "<game folder>"` writes the one shared mode script, built from `config\` and
  `scar\`, that every map imports. Run it after editing either.
- `release\pack_release.ps1` writes the release zip to `release\out\`. It copies the map files it cannot build from a
  game folder that has them installed.

| Folder | Holds |
|---|---|
| `src/dll/` | the DLL: `boot`, `loadout`, `lobby`, `tls`, `ui` |
| `src/maps/` | map descriptions |
| `scar/`, `config/` | game-mode scripts, their numbers, the hero map |
| `tools/` | build, install and map scripts |
| `release/` | the zip script and the files only the zip holds |
| `tests/` | tests mirroring `src/` and `tools/` |

