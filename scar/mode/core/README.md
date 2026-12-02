# core

These are the core components upon which the entire mode relies; all the features in the other folders depend on them.

## Settings

The `settings.scar` file creates a single settings table for the match. Values are applied in a specific order, with subsequent values overriding preceding ones, as follows:

1. `tuning.scar`: Contains values defined by the mod developers.
2. `supremacy.scar`: Contains options selected by the lobby host.
3. Values associated with the chosen intensity level (low, normal, or high).
4. Map-specific settings (if any) defined within `tuning.scar`.

If an unrecognized name or an invalid value is encountered, it is rejected, with the reason provided, ensuring that no typos go unnoticed. This file does not execute any in-game calls.

## Content check

- The `content_check.scar` file validates the event list and the catalog before the match begins.
- For instance, when an item in the catalog is checked, it must be assigned exactly one type (e.g., squads, buildings, abilities, pay, or heal).
- Furthermore, this type must correspond to its designated category, and the referenced blueprints must actually exist within the game.
- Events undergo a similar validation process; for example, a "blocker" (a unit or building that players must overcome within a set timeframe) requires a defined time limit, a hint, a reward, and a penalty.

## Feature list

- The `features.scar` file serves as a list of features.
- Each feature includes its name, the type of each of its settings, and a "start function," along with optional rows that display status information within the match panel.
- Features are activated in the order they are added, while the rows are arranged by rank, from lowest to highest.

## Sides

The `sides.scar` file defines who the enemy is; a computer player on the same team as the human players is considered an ally, while any other computer player is classified as an enemy.

## Spawning

- The `spawn.scar` file handles the deployment of squads for events and waves.
- These squads are distributed across a regular grid and appear sequentially with a slight time interval between them (referred to as a "stagger").
- If enemy squads are too close to the starting positions, they are relocated to positions further away.

- Since a computer player might take control of the squads we create for it and move them elsewhere, we "lock" these units to prevent such interference.
- Because a lock applied at the exact moment of spawning may not always be effective, we re-apply the lock after 3 seconds.
- Furthermore, commands can be re-issued to attacking units, for instance, if they happen to retreat.

- Regarding attacks, the bases of the human players are selected as targets on a rotating basis.
- Units entering the map utilize markers, such as `mkr_sup_entry_1`, `mkr_sup_entry_2`, and so on.
- If the map lacks these markings, a point located beside the midpoint of the line connecting the two bases is used.

## Announcements

The `announce.scar` file handles event logging; every line is printed, while events of particular importance to the player, such as the start of a new wave, are displayed as on-screen messages. These messages can be disabled by setting the parameter `announce = 0` in the `tuning.scar` file.

## Scoreboard and HUD feed

The `scoreboard.scar` file tracks the victory points held by each side and displays them on the in-game scoreboard. The point totals are checked once per second, and the data is updated only when the numbers change.

- The `hud_feed.scar` file outputs the rows and numerical values for the match panel, initially upon startup, and subsequently at one-second intervals.
- Our dynamic-link library (DLL) reads these lines and renders the panel.
- Since the `|` symbol is used as a field delimiter, it is stripped from any text.
- This data stream ceases once the match outcome has been decided.

## Start-up

Both `start_now.scar` and `auto_start.scar` are used to initiate this game mode; the steps are described in `scar/README.md`.

## Files

| File | Content |
|---|---|
| `settings.scar` | merging and checking the settings |
| `content_check.scar` | checking the event list and the catalog |
| `features.scar` | the list of features |
| `sides.scar` | enemies and allies |
| `spawn.scar` | placing, locking and ordering squads |
| `announce.scar` | on-screen messages |
| `scoreboard.scar` | victory points on the scoreboard |
| `hud_feed.scar` | lines for the match panel |
| `start_now.scar` | starting the settings, checks and features |
| `auto_start.scar` | gear and start-up at match start |

Tests are in `tests/scar/mode/core/`. Specs: `specs/mode/features`, `specs/mode/events`, `specs/mode/sides`, `specs/mode/announce`, `specs/mode/scoreboard`, `specs/mode/auto-start`, `specs/ui/match-hud`.
