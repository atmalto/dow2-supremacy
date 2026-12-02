# config

This folder contains the mod settings: specifically, the rules and numerical values read by the scripts located in the `scar/` directory.

- `supremacy.scar`: Contains options defined by the lobby host, such as victory timers, enabled features, intensity levels (low, normal, or high), and permitted events. As there is currently no lobby interface for these settings, this file must be edited manually.
- `tuning.scar`: Contains numerical values defined by the mod developers, such as tier-specific timings, enemy wave sizes for each intensity level, and custom settings for specific maps.
- `events.scar`: Includes a list of events, specifying when each event occurs, where it appears, and whether it is classified as a "blocker" or a "strike" event.
- `catalog.scar`: Lists what the events and enemy waves can spawn or give. Please add only those items that have been verified to function correctly during play.
- The numerical values related to intensity levels (low/high) and event timings are currently placeholders.
- All four `.scar` files are integrated into the shared script; therefore, the script must be rebuilt after any modifications are made.
- `supremacy_heroes.txt`: A separate file that defines which hero from the "Last Stand" mode transfers their equipment to which hero in "Skirmish" mode. This file is placed in the game's main directory; our DLL file reads it once when the game starts. It is essential that all players in a match have the exact same version of this file.

## Modifying rules during match setup

- The SCAR was originally designed to allow for rule modifications while the game is running; a Supremacy host would select these rules when setting up a match.
- The codebase has been structured into modules with this capability in mind; however, the interface and the underlying logic required to patch rules during match setup have not yet been implemented.
- Currently, the rules remain fixed once the "shared script", which is imported by every map, is built.
- Consequently, all maps share the same set of rules. While the `tuning.scar` file allows for the addition of map-specific settings, no such custom settings are currently in place.
- In the future, a UI overlay will enable the host to define custom match settings and share them with other players.

## Files

| File | Content |
|---|---|
| `supremacy.scar` | the lobby host's choices |
| `tuning.scar` | the mod developers' numbers |
| `events.scar` | the event list |
| `catalog.scar` | what events and waves spawn or give |
| `supremacy_heroes.txt` | skirmish hero to Last Stand hero |

Tests are in `tests/scar/mode/core/` and `tests/tools/mode/build_map_scar.test.js`. Specs: `specs/mode/features`, `specs/mode/events`, `specs/loadout/seat-dll`.
