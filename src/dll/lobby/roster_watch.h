#pragma once

// Logs the session id and the match entries whenever they change (spec loadout/seat-dll R8). Call from a
// thread of its own; never returns.
void watch_roster();
