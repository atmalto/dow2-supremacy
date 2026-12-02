# events

- An "event" is an occurrence that takes place during a match without being initiated by the players, for example, a flank attack.
- These events are defined in the `config/events.scar` file, while the specific elements summoned or granted by these events are specified in `config/catalog.scar`.
- An "allow" list, managed by the host, determines which events are enabled.
- An event can take the form of a "strike" (an immediate attack) or a "blocker," which locks a victory point until the players manage to defeat it.



## Triggers

- The `triggers.scar` file defines the timing of an event; events can be set to occur at a specific time, with the option for repetition.
- Alternatively, an event can be triggered a certain number of seconds after players capture a point, followed by a cooldown period.
- "Intensity" settings influence the duration of these repetition and cooldown intervals.
- This file does not execute any in-game programmatic calls.

## Locks

- The `lock.scar` file tracks the lifecycle of a "blocker" (made to be the turret in the demo maps), again without making any in-game calls.
- If players successfully defeat the blocker within the allotted time, they receive a reward; if time runs out, a "penalty" element appears and launches an attack against one of the human players' bases.
- In this scenario, the point becomes available again only once both the blocker and the penalty element have been eliminated.

## Running the events

- The `events_match.scar` file manages events as the match progresses.
- Once every second, it checks for newly captured points, advances the locks, and triggers any pending events.
- The location of an event is determined by its assigned `spot` property, as follows:

- `open_point`: A victory point not currently controlled by the human players.
- `held_point`: A victory point controlled by players (if none exists, a strike is directed toward one of the players' units instead).
- `trigger_point`: A point that has just been captured.
- `entry`: A side of the map from which an attack is launched toward a human player's base.

Points that are already locked are never selected; if no suitable location is available, the event is skipped.

- Take, for example, the `cult_ritual` event: this event occurs at an open victory point.
- The point shifts to a "neutral" state, and three squads of cultists appear; players are given 180 seconds to eliminate them.
- If they succeed, each player receives 500 units of requisition.
- If they fail, a "Great Unclean One" monster spawns.

- When a point is locked, we reset it to a neutral state every second.
- This is because the function used to disable point capture triggers a fatal SCAR error if applied to a "victory point."
- The match panel displays a timer, along with the event title and a hint.
- Events are always processed according to the order specified in the `allow` list, ensuring that all client machines behave consistently.

## Actions

The `actions.scar` file executes a single entry from the catalog, which may include:

- `squads`: Enemy squads attack their designated target or remain in place if no target exists. Squads granted as a reward join the players, with players receiving them in a rotating sequence.
- `building`: An enemy structure that is already fully constructed.
- `ability`: An ability used by the enemy, such as an artillery bombardment.
- `pay`: The granting of requisition resources to each player.
- `heal`: Restores full health points to all player squads.

The intensity level can also add squads to enemy groups, or remove them, provided that at least one squad remains.

## Files

| File | Content |
|---|---|
| `triggers.scar` | when events fire |
| `lock.scar` | the life of one blocker |
| `events_match.scar` | running the events, spots, locked points and panel rows |
| `actions.scar` | carrying out a catalog entry |

Tests are in `tests/scar/mode/events/`. Specs: `specs/mode/events`, `specs/mode/features`.
