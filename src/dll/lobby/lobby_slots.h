#pragma once

#include <cstdint>
#include <vector>

// The slots of the lobby the player is in, hosted or joined (spec ui/lobby-gear R34).

struct LobbySlotRecord {
  std::uint64_t online_id = 0;  // all ones for a slot with no player
  int hero_entry = -1;          // the army list's entry the slot holds
};

// By the picker's slot number. Empty when there is no lobby setup or the game's code is not the expected code.
// Call on the menu's thread only: it runs game code.
std::vector<LobbySlotRecord> read_lobby_slots();
