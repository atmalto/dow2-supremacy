# boot

## Why the DLL is called version.dll

DOW2 loads `version.dll` from the system folder, and Windows looks in the game's own folder first. So 
`version.dll` that gets placed beside `DOW2.exe` gets loaded instead , and it runs our code before the game does anything.

The catch is that the game really does call that DLL (it asks for file version information), so ours gets called through `version_forward.cpp`. The system's `version.dll` has 17 exports which we also export, i.e. the same 17 names, with each one being a small naked function that jumps through a table to the real functions:

```
game calls GetFileVersionInfoA  ->  our export  ->  jmp [system_exports[0]]  ->  C:\Windows\...\version.dll
```

The table is filled once by `load_system_version_dll()`, which loads the real DLL from the Windows system directory
and looks each name up with `GetProcAddress`. If that load fails, `DllMain` returns FALSE and the game stops, since
nothing could answer its version calls. `DOW2.exe` is a 32-bit program, so this is x86 inline assembly and the
export list has to match the 32-bit system DLL. A test reads the built DLL and compares the two lists.

## What happens at start-up

`DllMain` in `dllmain.cpp` is short on purpose. In order:

1. Load the system `version.dll`, so the forwarding works. 
2. Check that the process really is `DOW2.exe`. 
3. Check that this is the first copy in the process. `is_first_copy()` creates a mutex named after the process id.
   Note here, under Elite the DLL can be loaded twice (once as `version.dll`, once as `Elite_DLLs\supremacy.dll`), and the
   second copy must not hook the game a second time.
4. Read the command line for `-supremacy`.
5. Install the hooks, one `install_*` call per feature, in a fixed order, i.e. the player data hook and the session
   channel (loadout), the menu hooks (tls, the skirmish hero list (lobby), then the lobby gear screen, the wargear
   save (ready), the saved race fix and the save redirect. The lobby gear and the save redirect only happen  with `-supremacy` per Garrick's design preference. The wargear .sav is populated before the game loads it's data, which is why it sits where it does rn
6. Start a thread that writes the log

`install_*` functions return either `nullptr` (i.e. for when it works) or a short reason string (it could not, like when the game's code at that address isnt the code we expected. `boot` keeps each answer and does not stop. If
one hook is refused, that feature is off and the rest of the game and the other features carry on.

## Why the log is written from a thread

The log is in `Documents\My Games\Dawn of War II - Retribution\Logfiles\`, so to write it we first have to ask Windows
where Documents is through shell. Shell calls shouldn't be made while the loader is holding its lock, and
`DllMain` runs inside that lock. So `DllMain` only keeps the answers from the `install_*` calls, and a thread
(`report_start`) writes them slightly after. beisdes installing the menu buttons before anything else, because the game creates its Direct3D device soon after it starts. And once it is done writing it calls `watch_roster()`, which never returns, so the thread stays alive for as long as the game does.

## Logging

`dll_log.cpp` writes `supremacy_dll.log`. When the game starts, the last log is renamed to `supremacy_dll.prev.log`, so
relaunching doesn't wipe the match's log. `write_log` works like `printf` so a call opens the file,
adds one line and closes it again which is obv a slow design which was done for development purposes, but it only touches load and setup phases so it doesnt slow down the sim, and also assures catching the a bug if the game crashes so I opted to leave it for prod build.

The same file has three switches for testing: `is_loopback_test_on()`, `is_mock_player_test_on()` and
`is_joiner_test_on()`. Each one checks if a file with a certain name is sitting next to the log
(`supremacy_loopback.txt`, `supremacy_mock_player.txt`, `supremacy_joiner_test.txt`). They are there so the loadout code can be tested on one computer, without needing a second player for when i was testing ai only lobbies. Only `loadout` pertians to them and only if the file exists.

## Patching game code 


`code_patch.cpp` is how the other folders change the game's code (23 files use it) and is decoupled from last stand, etc.

- `has_code_bytes` checks that the bytes at an address are what we expect. It is for checking before a patch, so on a
  different game build, leave the code alone.
- `make_trampoline` copies the first N bytes of a function into new executable memory and adds a jump back to what
  follows them. Through the copy,  a hook can still call the original function.
- `patch_code_with_jump` overwrites N bytes (5 or more) with a jump to our function and fills what is left with nops.
- `patch_code_byte` changes one byte.
- `patch_call_target` points an existing 5-byte `call` at a different function
- `patch_import_call` points a 6-byte `call [import]` at a slot of ours
- `find_import` walks a module's import table and give back the slot it uses to call a given function.

Note on the trampoline: the bytes it copies have to be whole instructions that don't depend on where they sit (i.e. position-independent). It doesn't decode anything, so the caller has to know what is at the address, which is what `has_code_bytes` is for. Every write lifts the page protection, writes, puts the protection back and flushes the instructions cache. None of these put the original bytes back, i.e. there is no undo in here.

## launch_option

`has_launch_option(command_line, option)` tells us if the game was started with `-supremacy`.

## Files

| File | Content |
|---|---|
| `dllmain.cpp` | `DllMain`, the process and first-copy checks, the log thread |
| `version_forward.cpp/.h` | the 17 exports and the real DLL they jump to |
| `code_patch.cpp/.h` | the patching functions above |
| `dll_log.cpp/.h` | the log and the three test switches |
| `launch_option.cpp/.h` | reading the command line |

Tests: `tests/src/dll/boot/`: `version_exports.test.js` (needs a build) and `launch_option_test.cpp`
Specs: `specs/loadout/seat-dll` (R1, R1a, R1b, R6) and `specs/ui/lobby-gear` (R1)
