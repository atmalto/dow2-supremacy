# tls

TLS stands for The Last Stand, the game mode our heroes and wargear come from. This folder has three parts: `last_stand_memory`, which reads the game's data, `menu_hooks`, which intercepts the game's menu calls, and `tls_flow`, the old button flow that is switched off in the release.

## last_stand_memory

The game keeps its Last Stand data at fixed addresses. `DOW2.exe` isn't relocated, so the Last Stand manager at `0x133567C` and the game object at `0x1335A78` are the same on every run, and we read from them directly.

What can be read:

- the match players: up to 16 entries of 168 bytes each, holding the id, whether the player is human or AI, the race and the hero picked for that slot
- this computer's hero records, i.e. the Last Stand heroes the player has, up to 32
- the 8 seat records, which the loadout code fills in when a match starts
- the path of a blueprint, from the function `PropertyBagGroup::GetFilename` in `SimEngine.dll`

Two more functions turn a match entry and the session id into hex text for the log.

Note that these are plain reads with no checking. When another thread reads, the game may have freed the memory in the meantime, so `roster_watch` wraps its call in `__try`. Only `loadout` and `lobby` use this file.

## menu_hooks

The game's menus are movies (`.gfx` files). When a menu raises a callback such as `OnClickBack` or `OnSelectHero`, the call goes through the front end's FSCommand handler. `menu_hooks` replaces the first bytes of that handler, at `0x681AB0`, with a jump to ours. It does the same for a function the game runs every frame, at `0x40E25E`.

Before either patch is written, `has_code_bytes` compares the bytes at the address with the ones we expect. If they differ nothing is patched, the log says "unexpected bytes at ..." and the menus stay as they were.

Our command handler, `on_command`, runs first and passes the callback to `TlsFlow`. If `TlsFlow` says the game must not handle it, the call ends there. Otherwise it goes to the game's own handler as usual.

Our frame function, `on_frame`, saves the registers, calls `run_frame` and then jumps to the game's own frame code. Once per frame, `run_frame`:

1. updates the skirmish hero lists
2. builds the hero records, if the game has loaded the data but built no records
3. reads the requests the buttons made
4. ticks `TlsFlow`
5. runs the lobby gear screen

The buttons are drawn and clicked on the window and render threads, while `run_frame` runs on the menu thread. For this reason the buttons never call `TlsFlow`. A click sets an atomic flag and `run_frame` reads it on its next frame. In the other direction, the state the buttons need (is the lobby open, how far along is the loading bar) is copied to atomics at the end of every frame. These flags are the functions at the bottom of `menu_hooks.h`, and `ui` is the only caller.

If `TlsFlow` wants a callback raised, `run_frame` raises it on every handler it has seen so far, since each menu movie has its own handler. A handler whose movie has been unloaded throws an exception. It's caught and the handler is removed from the list.

## tls_flow

`tls_flow` is the old way of getting from Last Stand to a skirmish lobby, from before the lobby gear screen existed. It adds two buttons:

- "Play Supremacy" on the Last Stand gear screen, which opens a skirmish lobby with the hero that was picked
- "Configure Supremacy Hero" in the lobby, which goes back to Last Stand hero selection

To do this it raises the menus' own callbacks one after another, the same ones a player's clicks raise. Let's take "Play Supremacy". The flow backs out of Last Stand (`OnClickBack`), waits for the main menu to load, raises `OnClickPrivateMatch` to open a lobby, and then on the lobby's "Select Hero" screen it selects the army, selects the hero and accepts. Each of these is a `Step`.

`TlsFlow` doesn't access the game's memory. Callbacks and movie loads come in through `observe()`, and `tick()`, called once per frame, returns at most one callback to raise. Because of this it can be tested in plain C++ without the game running.

Other points:

- After a screen appears it needs about 60 frames before it accepts a callback, so each step waits 60 frames.
- While the trip runs, the screens in between are covered with a loading bar that fills as callbacks are raised. If the cover is still up after 1800 frames, the trip is dropped.
- When one of the game's own buttons is blocked, the flow shows a notice instead. This applies to "Select Hero" in a lobby that "Play Supremacy" opened, and to the gear screen's "Ready" when Last Stand was entered from a lobby.

With `-supremacy` all of this is off. `install_menu_hooks` is called with `!supremacy`, and when that is false it calls `switch_off()`. The reason is that "Select Hero" in the lobby now opens the gear screen itself (see `lobby/`). The hooks are still installed, since `run_frame` runs the lobby gear screen. This means the release never shows the two buttons, while a start without `-supremacy` does.

## Files

| File | Content |
|---|---|
| `last_stand_memory.cpp/.h` | the memory reads |
| `menu_hooks.cpp/.h` | the two hooks, `run_frame`, the flags for `ui` |
| `tls_flow.cpp/.h` | the step machine, loading titles and notice texts |

Test: `tests/src/dll/tls/tls_flow_test.cpp`. Specs: `specs/ui/tls-flow`, `specs/tls/loadout-read`, `specs/tls/loadout-apply`, `specs/tls/hero-flow`, and `specs/ui/lobby-gear` R7 and R23 for why the flow is off.
