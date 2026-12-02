#pragma once

// Whether the DLL may make the game write its Last Stand save (spec loadout/wargear-save R7, R8). `load_flags` are
// the manager's: 1 save read, 2 save not read, 4 stats read, 8 stats not read. Without the stats, a blank state could
// be one whose load failed, and writing it would overwrite the player's progress.
constexpr bool may_force_save(bool data_active, int load_flags) {
  constexpr int kStatsRead = 4;
  return data_active && (load_flags & kStatsRead) != 0;
}
