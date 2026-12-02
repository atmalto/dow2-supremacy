# loadout

The loadout is one Last Stand hero with the wargear it has equipped: right no it's 7 item slots and two values copied from the hero's record. This folder gets a loadout from the computer user that owns it into the match on every other client, and it also saved the wargear between game runs.

In order, this is what happens in a match:

1. Each client reads its own Last Stand heroes and sends every one of them to the other players' client.
2. Each client keeps what it receives, per player and hero.
3. When the match starts the game asks for the Last Stand data of every player. That fills that player's seat with the loadout we received for their hero where the game takes it from there.
4. Separately, the wargear a player sets on the gear screen is saved with the game's own Last Stand save.

## Reading and sending

`hero_values.cpp` turns a hero record into a `HeroLoadoutRecord`: the player's online id, the hero's blueprint path, the two value, and for each of the 7 slots an item id, a flag byte and the item's blueprint path. The id is the game's own item id. The path is sent along as well, so the other side can check that the id names the same item on its client.

`loadout_message.cpp` is the format those records travel in, one hero per message:

- `SUPL`, then a version byte (1)
- the player id (8 bytes) and the two numbers (4 bytes each)
- the hero's name, and then the 7 slots, each with its id (2 bytes), its flag (1 byte) and its name
- a name is a length byte followed by the characters

`decode_loadout` reads forward , never past the end, and  refuses anything that is not exactly one message. A message over 1200 bytes is ignored without being decoded.

`session_channel.cpp` hooks three functions of the game's session layer: sending data, the constructor of the "data received" event, and the function that processes a peer's message. We use a channel key (`0xE7`) the game doesn't use, so our messages sit next to its own without interfering them.

- After the game sends one of its own lobby messages (key 253), we send our heroes to all clients.
- When a lobby message from someone else has been processed, we send them again.
- A message that arrives on our key is decoded and kept.

Note that every distinct message is kept alive in a set, since the game may still hold the pointer after the send call returns. `local_online_id()` gives this player's profile id by asking the game's online service for it, and the log lines of this file are `send:`, `received:` and `kept own:`.

## Keeping what we receive

`received_loadouts.cpp` has the newest loadout per player and hero, up to 256 of them. It is used from two threads, so every call takes a mutex to ensure locks. Heroes are compared with `is_same_unit` from `unit_path.cpp`, which ignores case and a trailing `.rbf`.

Our own heroes go into the same store (`keep_sent`). Once another player is in the session the game doesn't hand our own message back to us, and the seat code needs it there as well.

## Filling the seat

The game has a function behind `LastStand_GetPlayerData` that is asked once per player when a match starts. `player_data_hook.cpp` hooks it (`0x833060`), and `answer_player_data` goes through these steps:

1. `choose_seat` (in `seat_choice.cpp`, pure logic with no game access) picks the loadout for the player. It refuses if Last Stand is actually active, if the player isn't in the match, if the seat is past the 8 records, if the player is an AI, if the army's hero list has no entry for the player, or if no loadout was received for that hero.
2. `FilledSeat` (in `hero_values.cpp`) writes the loadout into the seat record: the blueprint pointer, the two values and the 7 items. Before anything is written it resolves every item id and compares the item's path with the one that was sent. Any mismatch will prevent writing anything.
3. The game's function is called, and it reads the seat.
4. When the call returns, the destructor of `FilledSeat` puts the seat record back as it was.

`IsActive` needs to be on for LastStand_GetPlayerData to produce anything, and in a skirmish it isn't since skirmish is active - namely, not to tamper with skirmish related setup that we haven't fully decoded. `active_check_patch.cpp` replaces that compare at `0x833079` with a small function: the stock answer if the data is active, and also while an `OpenActiveCheck` object exists. The hook creates one just for its call. Note that nothing is written to `IsActive` itself.

A seat for an AI is refused, except in the one-computer tests below.

## The hero map

A player picks a skirmish hero, but the loadout is stored under a Last Stand hero. `hero_map.cpp` reads `supremacy_heroes.txt` (`<skirmish unit> = <Last Stand unit>` per line  where `hero_map_file.cpp` loads it once, from the folder of the game's exe. With no file nothing is matched  with a log note.

`seat_choice`:  a seat's hero gets the loadout received for that hero itself, if there is none, the one for the Last Stand hero the map provides it.

`hero_match.cpp` decides which army list entry a hero pick becomes, which heroes get added to an army's list, and what the "Select Hero" screen may preselect. It has no game access and is called by `lobby`.

### Note on runtime matching that was previously implemented

Two groups of functions are switched off. In `hero_match`, `match_last_stand_hero` and `heroes_of_army_folder` guessed a hero by comparing names - partial or exact string matching, and `sent_heroes` chose one hero per race to send.

## The wargear save

Last Stand keeps its heroes and gear in `LastStand.sav`. A skirmish player changes gear in the lobby, outside a Last Stand match, so we make the game's own writer run ourselves. That takes three patches in `wargear_save.cpp`.

- The save loader, when it meets a hero the game doesn't have, reads it into a blank record, and the stock game crashes on the nullptr that follows (`0x7E1152`). We give a blank record an empty list to walk.
- The loader's validator rejects a hero whose best wave is under 1 (`0x7DDA8F`). The compared number is changed from 1 to 0, so a hero with a best wave of 0 is accepted.
- The save writer returns early when no hero has experience or prestige (`0x7A4FE4`). That jump now checks a `forcing` flag, and when it is on the writer goes on.

The loader is patched first. A save the game can't read back must never be written.

`save_wargear()` is called when the gear screen closes. It runs the game's own writer, if `may_force_save` agrees: the data has to be active and the stats have to be loaded (flag 4). Without the stats, a blank state could be one whose load failed, and writing it would overwrite the player's progress.

`save_redirect.cpp` keeps this away from the stock file, and runs with `-supremacy` only. The game turns the file name into bytes for Steam in two places (`0x4E8CB5` for reading, `0x4E93B2` for writing). We replace the `WideCharToMultiByte` call there.

- Writing: `LastStand.sav` becomes `supremacyTLS.sav`.
- Reading: the same, but only if `supremacyTLS.sav` already exists in Steam's remote storage. Otherwise the stock `LastStand.sav` save is read.

So under `-supremacy` the player's own `LastStand.sav` is never written. Writing is patched first, so a run that reads the stock save can never write it. `save_name.h` holds the two names and the choice.

## For testing on one computer

`mock_player.cpp` makes a second player out of the first one: the same heroes under a made-up id, each with only the first item. With the file `supremacy_mock_player.txt` beside the log (see `boot`) `session_channel` sends them as well, and the seat for one AI gets a loadout in the match. `supremacy_loopback.txt` fills an AI seat with the first human's loadout. `supremacy_joiner_test.txt` stops our heroes from being sent after the game's own outgoing lobby messages, so this computer only sends after it has received one.

## Files

| File | Content |
|---|---|
| `player_data_hook.cpp/.h` | the hook that fills a seat when the game asks |
| `active_check_patch.cpp/.h` | the `IsActive` check, opened for that call |
| `seat_choice.cpp/.h` | which received hero goes into which seat |
| `hero_values.cpp/.h` | hero record to values and back, `FilledSeat` |
| `loadout_message.cpp/.h` | the message format |
| `session_channel.cpp/.h` | the three session hooks, send and receive |
| `received_loadouts.cpp/.h` | the store of what was received |
| `hero_map.cpp/.h`, `hero_map_file.cpp/.h` | the hero map and its file |
| `hero_match.cpp/.h` | which hero a pick becomes, used by `lobby` |
| `unit_path.cpp/.h` | comparing blueprint paths |
| `wargear_save.cpp/.h` | the three patches and `save_wargear()` |
| `save_rule.h`, `save_name.h` | when a save may be forced, the two file names |
| `save_redirect.cpp/.h` | the save file name swap |
| `mock_player.cpp/.h` | the made-up second player |
| `sent_heroes.cpp/.h` | switched off |

Tests are in `tests/src/dll/loadout/`, one per pure file (`hero_map`, `hero_match`, `loadout_message`, `mock_player`, `save_name`, `save_rule`, `seat_choice`, `sent_heroes`, `unit_path`). Specs are in `specs/loadout/`: `seat-dll`, `travel`, `seat-fill`, `hero-loadout`, `wargear-save` and `desync-checks`.
