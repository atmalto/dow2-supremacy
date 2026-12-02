# scar

This folder contains SCAR scripts for the "Supremacy" mode: the portion of the mode that executes during gameplay. The `mode/` directory houses the mode's rules and features, while the `loadout/` directory gives each hero their "Last Stand" gear.

## How the scripts reach the game

- Files are not handled individually; instead, the `tools/mode/build_map_scar.js` script merges them into a single "shared script," which is then saved to `GameAssets\Data\Simulation\Scar\Supremacy\supremacy_mode.scar` within the game directory.
- Each `sup_` map-specific script consists of only a single line that imports this shared script.
- Consequently, whenever a setting or rule is modified, simply rebuilding the shared script automatically applies the change across all maps.

The files are merged in the following order:

1. The four configuration files: `supremacy`, `tuning`, `events`, and `catalog`.
2. The `loadout/hero_loadout.scar` file.
3. The mode files, following the sequence defined in the `MODE` list within the build script.
4. The `core/start_now.scar` file, encapsulated within a function named `SupBoot_Mode()`.
5. The `core/auto_start.scar` file.

- Each file is placed within its own `do ... end` block, ensuring that variables defined with the `local` keyword remain scoped exclusively to that file.
- It should be noted that the order is of critical importance.
- Any file that depends on another file must come after the file it depends on.

## How the mode starts

The player does not need to press anything or manually execute any commands.

1. The game triggers a map-specific script, which in turn imports the shared script.
2. The `auto_start.scar` file instructs the game to execute `SupBoot_Queue` during the match initialization phase (`Scar_AddInit`).
3. `SupBoot_Queue` begins distributing equipment; heroes that have not yet appeared in the game receive their gear the moment they spawn.
4. `SupBoot_Queue` also adds a rule called `SupBoot_Start`, which is executed on the very first "tick" of the game. This ensures that all other initialization processes are complete before the mode begins.
5. `SupBoot_Start` executes `SupBoot_Mode()`, which is the code contained within the `start_now.scar` file:
    - Settings are gathered from configuration files and the map name, then validated.
    - The event list and catalog are reviewed; for instance, the system verifies that the game contains the blueprints specified therein.
    - If an error is detected, the mode will not start, and the reason will be documented in the log.
    - If everything is in order, the features are activated, followed by the scoreboard and the HUD feed.

## Features

- "Victory," "AI boost," "tech," "momentum," "waves," and "events" are called "features."
- Each feature is added to a list in the `core/features.scar` file, which includes its name, settings, and a "start function."
- Taking "waves" as an example: it is added under the name `waves`, and when a match begins, its start function is invoked with the required settings passed as parameters.
- If the `on` property for the `waves` feature is set to `false`, it is skipped.
- Furthermore, if a start function returns `false`, subsequent features, as well as the scoreboard and the HUD feed, will not be activated.

## Rules files and match files

The "Victory," "tech," "momentum," and "waves" features are each divided into two files:

- A `*_rules.scar` file: This contains only the rules and makes no in-game calls; values are passed as arguments, and results are returned.
- A `*_match.scar` file: This component handles interaction with the game, executing the rules as the match progresses.

- This mechanism allows for the testing of rules by passing arbitrary values, eliminating the need to wait for a match to reach a specific stage.
- The "events" feature follows the same approach; its `triggers` and `lock` files do not perform any in-game calls.
- As for "AI boost," it consists of only a single file.

## Files

| Folder or file | Content |
|---|---|
| `mode/core/` | settings, content check, feature list, spawning, announcements, scoreboard, HUD feed, start-up |
| `mode/victory/` | victory points |
| `mode/ai_boost/` | extra resources and attacks for computer players |
| `mode/tech/` | timed tech tiers |
| `mode/momentum/` | enemy morale |
| `mode/waves/` | enemy waves |
| `mode/events/` | events |
| `loadout/hero_loadout.scar` | hero gear |

Tests are in `tests/scar/`, and `tests/tools/mode/build_map_scar.test.js` for the build. Specs: `specs/mode/auto-start`, `specs/mode/features`.
