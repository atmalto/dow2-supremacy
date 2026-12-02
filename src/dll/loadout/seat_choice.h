#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "hero_map.h"
#include "received_loadouts.h"

// Which received hero goes into which match seat, or why none (spec loadout/travel R4, R8, R18). Pure.
struct MatchPlayerRecord {
  int id;
  bool human;
  std::string race;         // the match entry's name: "orks", "space_marines"
  std::uint64_t online_id;  // the player's identity, as its messages carry it; 0 for an AI
  std::string hero;         // the unit of the army list entry the match entry names; "" when the list lacks it
};

// Switched off (spec loadout/travel R18): nothing calls folder_of_race; kept with its test.
struct RaceFolderRecord {
  std::string group;   // "racebps\orks"
  std::string folder;  // its path_name, "race_ork"
};

// The folder of the race group named `race_name`, or "".
std::string folder_of_race(const std::vector<RaceFolderRecord>& races, const std::string& race_name);

// The match entry's type value as the reading computer sees it: 0 its own player, 3 a player on another computer.
bool is_human_player_type(int type);

struct SeatChoice {
  int seat = -1;
  HeroLoadoutRecord loadout;
  const char* refusal = nullptr;  // set when nothing is to be written
};

// The one-computer tests: whose received hero also fills one AI seat.
enum class AiSeatTest { Off, Loopback, MockPlayer };

// A seat gets the loadout received for its hero, else for the hero `map` gives that one. With a test on, the first AI
// seat so served by the test's sender is filled too: the first human (Loopback) or the made-up player (MockPlayer).
SeatChoice choose_seat(bool is_active, const std::vector<MatchPlayerRecord>& players, const ReceivedLoadouts& received,
                       int player_id, AiSeatTest ai_test, const HeroMap& map = {});
