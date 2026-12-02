# lobby

This folder is the skirmish lobby side of the DLL. With `-supremacy`, "Select Hero" in a skirmish lobby opens the Last Stand gear screen of the matching hero, over the lobby, and the wargear is chosen there.

In order, this is what happens when a player picks a hero in the lobby:

1. The player opens "Select Hero". The game's picker (the "Select Hero" panel) is filled and sends its preselected hero to the lobby.
2. The player clicks a hero and presses "Ready".
3. If it is the player's own slot and the pick has a Last Stand hero (through the hero map, or because the pick is a Last Stand hero already), we hand the lobby that hero's entry instead.
4. Right after the game has taken the "Ready", we open the gear screen of that hero over the lobby.
5. When the gear screen closes, the wargear is saved and our heroes are sent again to the other clients (see `loadout`).

## The picker hooks

Four hooks are on the game's "Select Hero" panel, which the code calls the picker. The `picker_*` files hold one each. Two more are on the lobby around it.

- `picker_open_hook.cpp` (`0x488942`): when the picker is filled, the game sends the preselected entry to the lobby which we replace with `choose_entry_on_open`. The picker keeps what its screen shows. The slot's own entry is sent when the screen lacks a button for it, since the screen has three hero buttons and an added hero would exist past them.
- `picker_accept_hook.cpp` (`0x488AED`): "Ready". Before the game's handler, `choose_entry` can change the entry the picker hands the lobby. After it, `open_pending` would the gear screen.
- `picker_view_hook.cpp` (`0x488868`): when the picker is filled without its 3D hero view, we rebuild the view. This is needed, because a gear screen shown over the picker would otherwise leave "Select Hero" crashing. It's also made to remember which lobby slot the picker was filled for (`picker_slot()`).
- `picker_model_hook.cpp`: the picker calls one function (`0x464209`) from three places (fill, hero click, race change) to load a hero's model. We point those three calls at ours. For the player's own slot, `show_picked_model` loads the model of the matched Last Stand hero, with its gear, into the picker's view. This one is optional: if it can't be placed or fails, the game shows its own model.
- `lobby_list_hook.cpp` and `setup_check_hook.cpp`: see the next part.

Every hook compares the game's bytes first, like in `boot`, and `prepare_lobby_gear()` in `lobby_gear_run.cpp` installs them in a fixed order. `prepare_lobby_gear()` only runs with `-supremacy`, and only when the menu hooks of `tls` are in.

## The gear screen and active data

The game's gear screen is part of Last Stand, and it only works while the Last Stand data is active (byte `0xC` of the Last Stand manager). In a skirmish it is not active. `gear_screen.cpp` does the game-side work:

- `activate_last_stand_data()` runs the game's own activate function (`0x7A4840`), and remembers that we did it, so that `release_last_stand_data()` only undoes what we did.
- `show_gear_screen(hero_index)` finds the game's gear screen and its "forms" screen in the front end's screen list, fills the gear screen with the hero's record (`0x4A4020`), hides the forms and shows the gear screen. A flag is cleared so that its "Back" returns to what is underneath, i.e. the lobby.
- `hide_gear_screen()` does the opposite. `is_gear_screen_visible()` tells us if the player closed it with the game's own buttons.

While the data is active the lobby itself misreads things, so two hooks make it read as inactive for as long as the game runs one function each, then put it back afterwards:

- `lobby_list_hook.cpp` (`0x4911C4`): the player list draw. Otherwise each slot shows the Last Stand hero with the same entry number.
- `setup_check_hook.cpp` (`0x44618C`): the setup check, which decides if "Start Skirmish" can be used. Otherwise the lobby is checked as if it were Last Stand, and can't be started after the gear screen.

`needs_hero_records()` and `load_hero_records()` belong here as well. The hero records of this client are empty until the data has been activated once, and the sender in `loadout` needs them. `run_frame` in `tls` calls them when the game has the data but no records.

## LobbyGear

`lobby_gear.cpp` is the small state machine that follows the gear screen. It has no game access: what happened comes in (`opened()` and `tick()` once per frame) and what to do comes out as a `GearStep`. That is why it has a plain C++ test.

- Idle, then `opened(true)` once the screen is up: Showing. If opening failed it goes to Releasing right away.
- Showing, until the lobby is gone or the screen isn't visible. That returns `Closed` (the player closed it, the lobby is still up) or `Dismiss` (the lobby is gone under it, so take the screen down). Both go on to Releasing.
- Releasing for 60 frames, then `Release`, and the data is deactivated. The data stays active that long after the screen closes at which a save is made, not at the release.

`run_lobby_gear()` is called once per frame from `run_frame` in `tls`, and acts on the step: `Closed` and `Dismiss` call `save_wargear()` (`loadout`), `Closed` sends the heroes again, `Dismiss` hides the screen, and `Release` deactivates the data.

## Hero lists

The picker only lists skirmish heroes, so the Last Stand heroes have to be added. `skirmish_roster.cpp` finds the game's races through the property bag manager of `SimEngine.dll`, each with its hero list (entries of 2088 bytes). The Last Stand heroes the game parsed from `tuning\tuning_info` (a mod's heroes are among them) are read at run time, so no hero is named in the code.

Once per frame, `update_skirmish_roster()` adds the heroes the hero map gives to a race's list units, if the list is still missing them. It uses the game's own copy and grow functions; the Last Stand hero's portrait is also used as its side panel, since Last Stand has no art for it. A map line naming a Last Stand hero the game doesn't have is ignored, with a log line.

The preselect guard gets in before anything is added. The picker preselects an entry where an added entry past the third button can't be highlighted. `preselectable_entry` (in `loadout/hero_match`) picks a button that exists instead: the hero's own if there is one, else the last one picked, else the first.

The same file has the readers the other hooks use: `read_army_heroes(race)`, `read_parsed_hero_units()` and `read_race_ids()`.

## Own slot

`lobby_slots.cpp` reads the slots of the lobby the player is in, hosted or joined: the online id and the hero entry of each, up to 16. It asks the game's setup service for the session, makes a setup record with the game's own constructor, lets the session fill it, reads it and frees it. It runs game code, so it is for the menu thread only. A pick is only changed when `is_own_slot` says the slot belongs to this client's online id. Other players' slots are left alone.

## Saved army

`saved_race.cpp` is rather installed with or without `-supremacy` while the game keeps the last army in `Settings\playercfg.lua`, shared by Elite and the regular game. After Elite saves an army the regular game doesn't offer (e.g. Tau), the lobby slot takes it and the match has no base.

The patch is in the game's saved-army reader (`0x4635A9`), right after it has the value. `army_for_saved` (in `army_rule.h`) leaves it as it is when nothing is saved, or when the game has no Eldar race to fall back to. Otherwise a saved army that the game's races don't have, or that "Select Hero" leaves out (the regular game's Tau and Necron), becomes Eldar. `playercfg.lua` isnt editted ever.

## Roster watch

`roster_watch.cpp` is a thread of its own, started by `boot`. Every second it reads the session id and the match entries (through `tls`'s `last_stand_memory`) and logs them with `roster:` when they change. The read is inside `__try`, since the game may free the list during it.

## Not used

- `pick_selected_tls_hero()` is for the old flow of `tls` ("Play Supremacy"), which is off with `-supremacy`.
- `read_race_folders()` is only meant for `folder_of_race` in `loadout`, which is switched off. Nothing calls it.

## Files

| File | Content |
|---|---|
| `lobby_gear_run.cpp/.h` | `prepare_lobby_gear()`, `choose_entry`, `open_pending`, `run_lobby_gear()` |
| `lobby_gear.cpp/.h` | the state machine of the gear screen |
| `gear_screen.cpp/.h` | the game-side gear screen and the active data |
| `gear_model.cpp/.h` | loading a hero's model into the picker's view |
| `picker_open_hook.cpp/.h` | the entry sent when "Select Hero" opens |
| `picker_accept_hook.cpp/.h` | "Ready" |
| `picker_view_hook.cpp/.h` | rebuilding the picker's hero view, `picker_slot()` |
| `picker_model_hook.cpp/.h` | the three model loads of the picker |
| `lobby_list_hook.cpp/.h` | the player list draw |
| `setup_check_hook.cpp/.h` | the setup check |
| `lobby_slots.cpp/.h` | the lobby's slots, own slot |
| `skirmish_roster.cpp/.h` | the armies' hero lists, adding Last Stand heroes |
| `saved_race.cpp/.h`, `army_rule.h` | the saved army fix |
| `roster_watch.cpp/.h` | the roster log |

Tests are in `tests/src/dll/lobby/`: `lobby_gear_test.cpp` and `army_rule_test.cpp`. Specs: `specs/ui/lobby-gear`, `specs/lobby/saved-race`, `specs/loadout/seat-dll` (R8 for the roster log).
