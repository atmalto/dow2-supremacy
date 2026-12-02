# loadout

The `hero_loadout.scar` file equips a player's hero in "skirmish" mode with gear derived from "The Last Stand" mode.

- The gear is provided in the form of a record containing the blueprint (`sbp`) of a "Last Stand" hero, along with 7 equipment slots, which is the same data structure returned by the in-game function `LastStand_GetPlayerData`.
- During a match, our dynamic-link library (DLL) supplies this function with the data submitted by each player.
- Players are processed sequentially, according to their order in the game.
- The hero is equipped upon spawning; this process occurs only once per player.
- The hero is identified from among the player's units by matching its blueprint against the `sbp` provided in the record, or by verifying that its blueprint is under `heroes` or belongs to a "Last Stand" hero.
- Equipment slots are populated in a fixed order: two weapons, one piece of armor, three accessories, and one commander-specific accessory. All participating clients must execute the same equipping commands.
- If a hero cannot equip a specific item, the event is logged, the item is skipped, and the process continues with the remaining items.
- Players for whom no record exists (such as AI-controlled players) remain unaffected.
- Every outcome of this process is logged using the tag `SUP_LOADOUT`.
- It is also possible to provide records via a script, with one record assigned to each race, where the appropriate record is selected based on the hero's race. These records are applied only in matches that feature a single human player, since the other clients would not execute the same commands.

## Files

| File | Content |
|---|---|
| `hero_loadout.scar` | putting the Last Stand gear on the heroes |

Tests are in `tests/scar/loadout/`. Specs: `specs/loadout/hero-loadout`. The DLL side is described in `src/dll/loadout/README.md`.
