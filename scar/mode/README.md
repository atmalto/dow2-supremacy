# mode

Here, we outline the smaller features of this mode. Both the `core/` and `events/` directories contain their own respective README files.

## Victory

- Players win by controlling all three Victory Points for a specified duration (120 seconds by default).
- If any of these points are lost, the countdown resets.
- If players fail to achieve this within the total match time (2400 seconds), they lose.
- If the countdown begins before the match time expires, it is permitted to complete even after that time has elapsed.
- The map must contain exactly three Victory Points; otherwise, the mode will not start.
- Furthermore, the game's native Victory Point ticker is disabled.
- The `vp_rules.scar` file defines these rules, while `vp_match.scar` checks them once per second and ends the match when the conditions are met.

## Waves

- A "wave" is defined as a group of enemy squads attacking a human player's base.
- The first wave arrives after a set duration (`first`), followed by subsequent waves at fixed intervals (`every`).
- The size of these waves increases over time and with the number of players.
- For instance, at a normal intensity level with two players, the first wave arrives at the 300-second mark and consists of 4 squads (3 base squads plus 1 additional squad for the second player), while the following wave consists of 5 squads.
- There is a cap (`max_alive`) on the number of wave squads that can be active simultaneously; if there is insufficient capacity, the arrival of a wave is deferred until space becomes available.
- Squad types are determined by the `wave_roster` list found in the catalog, whose rows are used in a rotating sequence.
- The match panel also displays a timer indicating the time remaining until the arrival of the next wave.

## Tech

- Instead of requiring research to advance through tiers, players reach them at set times: Tier 2 at 600 seconds and Tier 3 at 1200 seconds.
- At the start of the match, the research for these tiers is removed; once the designated time is reached, each player automatically receives an upgrade specific to their faction.
- If the time of a tier is set to 0, that tier is left to the standard research used in regular matches.

## Momentum

- The enemy has a "morale" meter; eliminating an enemy squad reduces this meter by one point.
- When the meter is completely depleted, enemy units retreat, and the enemy computer players are temporarily switched off (blockers remain in place).
- Afterward, the computer players are switched back on, the attacking units receive their orders again, and the morale meter is fully replenished.
- On the "Normal" intensity setting, 20 squads must be destroyed to empty the meter, resulting in a 150-second period of inactivity.
- Note that any squads destroyed during this downtime do not count toward the next depletion.

## AI boost

At the beginning of the match, every computer-controlled player, including allies, receives additional resources (requisition, power, and population). If the aggression level is set to a value greater than 0, the behavior of these players will also be adjusted to the most aggressive values available within the game's original scripts.

## Files

| Folder | Content |
|---|---|
| `victory/` | `vp_rules.scar` the rules, `vp_match.scar` the match side |
| `waves/` | `waves_rules.scar` timing and size, `waves_match.scar` spawning and the timer row |
| `tech/` | `tech_rules.scar` due tiers, `tech_match.scar` removing and granting them |
| `momentum/` | `momentum_rules.scar` the meter, `momentum_match.scar` retreat, pause and the meter row |
| `ai_boost/` | `ai_boost.scar` resources and aggression |

Tests are in `tests/scar/mode/`. Specs: `specs/mode/vp-hold`, `specs/mode/waves`, `specs/mode/extras`, `specs/mode/sides`, `specs/mode/features`.
